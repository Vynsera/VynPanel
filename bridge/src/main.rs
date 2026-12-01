#![cfg_attr(all(windows, not(debug_assertions)), windows_subsystem = "windows")]
use serde::{Deserialize, Serialize};
use std::{fs, io::Write, net::{TcpListener,TcpStream}, path::PathBuf, sync::{Arc,Mutex,mpsc::{self,SyncSender}}, thread, time::{Duration,Instant,SystemTime,UNIX_EPOCH}};
use tungstenite::{accept_hdr_with_config, handshake::server::{Request,Response,ErrorResponse}, protocol::WebSocketConfig, Message};
const SIZE: u32 = 148;
const COVER_LEN: usize = (SIZE*SIZE*2) as usize;
#[derive(Deserialize)]
struct Config { bind: String, port: u16, token: String, #[serde(default="default_source")] source_match: String }
fn default_source()->String { "spotify".into() }
#[derive(Clone, Default, Serialize, PartialEq, Eq)]
struct Status { connected: bool, title: String, artist: String, album: String, playing: bool, position_ms: u64, duration_ms: u64, cover_id: u32, has_cover: bool }
struct Snapshot { status: Status, cover: Arc<Vec<u8>>, seq: u64, measured: Instant }
impl Default for Snapshot { fn default()->Self { Self {status:Status::default(),cover:Arc::new(Vec::new()),seq:1,measured:Instant::now()} } }
type Shared = Arc<Mutex<Snapshot>>;
#[derive(Clone,Copy)]
enum Action { Previous, Toggle, Next }
#[derive(Clone,Copy)]
enum Event { Refresh, Action(Action) }
fn epoch()->u64 { SystemTime::now().duration_since(UNIX_EPOCH).unwrap_or_default().as_secs() }
fn root()->PathBuf { std::env::current_exe().ok().and_then(|p|p.parent().map(|p|p.to_path_buf())).unwrap_or_else(||PathBuf::from(".")) }
fn log(s:&str) { eprintln!("{s}"); let p=root().join("bridge.log"); if fs::metadata(&p).map(|m|m.len()>256_000).unwrap_or(false) { let _=fs::remove_file(&p); } if let Ok(mut f)=fs::OpenOptions::new().create(true).append(true).open(p){ let _=writeln!(f,"{} {s}",epoch()); } }
fn rgb565(raw:&[u8])->Option<Vec<u8>> { let img=image::load_from_memory(raw).ok()?; let img=img.resize_to_fill(SIZE,SIZE,image::imageops::FilterType::Triangle).to_rgb8(); let mut out=Vec::with_capacity(COVER_LEN); for p in img.pixels(){let n=((p[0] as u16 & 0xf8)<<8)|((p[1] as u16 & 0xfc)<<3)|(p[2] as u16>>3);out.extend_from_slice(&n.to_le_bytes());} Some(out) }
fn publish(shared:&Shared, mut status:Status, cover:Option<Vec<u8>>) { let mut s=shared.lock().unwrap(); if let Some(c)=cover { if c.as_slice()!=s.cover.as_slice() {status.cover_id=s.status.cover_id.wrapping_add(1);s.cover=Arc::new(c);} else {status.cover_id=s.status.cover_id;} } else {status.cover_id=s.status.cover_id;} status.has_cover=!s.cover.is_empty(); if s.status!=status {s.status=status;s.seq=s.seq.wrapping_add(1);s.measured=Instant::now();} }
fn serve_client(stream:TcpStream, config:Arc<Config>, shared:Shared, tx:SyncSender<Event>)->Result<(),Box<dyn std::error::Error>> {
    stream.set_read_timeout(Some(Duration::from_secs(3)))?; stream.set_write_timeout(Some(Duration::from_secs(3)))?;
    let expected=format!("/deck/{}",config.token);
    let mut ws_config=WebSocketConfig::default(); ws_config.max_message_size=Some(1024); ws_config.max_frame_size=Some(1024);
    let mut ws=accept_hdr_with_config(stream, move |req:&Request,res:Response| -> Result<Response,ErrorResponse> { if req.uri().path()!=expected || req.headers().contains_key("origin") {return Err(tungstenite::http::Response::builder().status(401).body(Some("Unauthorized".into())).unwrap());} Ok(res) },Some(ws_config))?;
    ws.get_mut().set_read_timeout(Some(Duration::from_millis(250)))?;
    let mut last_seq=0; let mut last_cover=None; let mut heartbeat=Instant::now();
    loop {
        let (seq,status,cover)= {let s=shared.lock().unwrap(); let mut st=s.status.clone(); if st.playing && st.duration_ms>0 {st.position_ms=(st.position_ms+s.measured.elapsed().as_millis() as u64).min(st.duration_ms);} (s.seq,st,s.cover.clone())};
        if seq!=last_seq || heartbeat.elapsed()>Duration::from_secs(20) {
            let msg=serde_json::json!({"type":"status","media":status,"epoch":epoch()});
            ws.send(Message::Text(msg.to_string().into()))?; last_seq=seq;heartbeat=Instant::now();
            if last_cover!=Some(status.cover_id) { if status.has_cover { for (i,chunk) in cover.chunks(2048).enumerate() { let mut packet=Vec::with_capacity(chunk.len()+4);packet.extend_from_slice(&((i*2048) as u32).to_le_bytes());packet.extend_from_slice(chunk);ws.send(Message::Binary(packet.into()))?; } } last_cover=Some(status.cover_id); }
        }
        match ws.read() {
            Ok(Message::Text(text))=> {let action=match text.as_str(){"previous"=>Some(Action::Previous),"toggle"=>Some(Action::Toggle),"next"=>Some(Action::Next),_=>None};if let Some(a)=action {let _=tx.try_send(Event::Action(a));}},
            Ok(Message::Close(_))=>break, Ok(_)=>{ws.flush()?;},
            Err(tungstenite::Error::Io(e)) if matches!(e.kind(),std::io::ErrorKind::WouldBlock|std::io::ErrorKind::TimedOut)=>{},
            Err(e)=>return Err(e.into()),
        }
    } Ok(())
}
#[cfg(windows)] mod media;
#[cfg(windows)] fn run()->Result<(),Box<dyn std::error::Error>> {
    use std::sync::atomic::{AtomicUsize,Ordering};
    let config:Arc<Config>=Arc::new(serde_json::from_str(&fs::read_to_string(root().join("bridge.json"))?)?);
    if config.token.len()<24 || !config.token.bytes().all(|c|c.is_ascii_alphanumeric()||c==b'-'||c==b'_') || config.source_match.trim().is_empty(){return Err("Invalid bridge.json: use a random URL-safe token (24+ chars) and nonempty source_match".into());}
    let listener=TcpListener::bind((config.bind.as_str(),config.port))?; let shared=Arc::new(Mutex::new(Snapshot::default()));let (tx,rx)=mpsc::sync_channel(32);
    let media_shared=shared.clone();let media_tx=tx.clone();let source=config.source_match.to_lowercase();thread::spawn(move||media::worker(media_shared,media_tx,rx,source));
    log(&format!("Listening on {}:{} (WebSocket)",config.bind,config.port));let active=Arc::new(AtomicUsize::new(0));
    for incoming in listener.incoming(){match incoming {Ok(stream)=>{if active.fetch_add(1,Ordering::SeqCst)>=4{active.fetch_sub(1,Ordering::SeqCst);continue;}let (c,s,t,a)=(config.clone(),shared.clone(),tx.clone(),active.clone());thread::spawn(move||{let _=serve_client(stream,c,s,t);a.fetch_sub(1,Ordering::SeqCst);});},Err(e)=>log(&format!("Accept: {e}"))}} Ok(())
}
#[cfg(not(windows))] fn run()->Result<(),Box<dyn std::error::Error>> {Err("Windows 10/11 required".into())}
fn main(){if let Err(e)=run(){log(&format!("Fatal: {e}"));std::process::exit(1);}}
#[cfg(test)] mod tests { use super::*; #[test] fn cover_encoding(){let img=image::RgbImage::from_pixel(2,2,image::Rgb([255,0,0]));let mut bytes=std::io::Cursor::new(Vec::new());image::DynamicImage::ImageRgb8(img).write_to(&mut bytes,image::ImageFormat::Png).unwrap();let pixels=rgb565(bytes.get_ref()).unwrap();assert_eq!(pixels.len(),COVER_LEN);assert_eq!(&pixels[..2],&[0,248]);} #[test] fn publish_cover(){let s=Arc::new(Mutex::new(Snapshot::default()));publish(&s,Status::default(),Some(vec![1,2]));assert_eq!(s.lock().unwrap().status.cover_id,1);publish(&s,Status::default(),Some(vec![1,2]));assert_eq!(s.lock().unwrap().status.cover_id,1);publish(&s,Status::default(),Some(vec![]));assert_eq!(s.lock().unwrap().status.cover_id,2);} }
