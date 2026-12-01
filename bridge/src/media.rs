use super::*;
use std::sync::mpsc::Receiver;
use windows::{core::Result as WinResult, Foundation::TypedEventHandler, Media::Control::{GlobalSystemMediaTransportControlsSessionManager as Manager, GlobalSystemMediaTransportControlsSession as Session, GlobalSystemMediaTransportControlsSessionPlaybackStatus as Playback}, Storage::Streams::DataReader, Win32::System::WinRT::{RoInitialize,RO_INIT_MULTITHREADED}};

fn thumbnail(media:&windows::Media::Control::GlobalSystemMediaTransportControlsSessionMediaProperties)->Option<Vec<u8>> {
    let stream=media.Thumbnail().ok()?.OpenReadAsync().ok()?.get().ok()?;
    let size=stream.Size().ok()?;if size==0||size>4*1024*1024{return None;}
    let reader=DataReader::CreateDataReader(&stream.GetInputStreamAt(0).ok()?).ok()?;
    if reader.LoadAsync(size as u32).ok()?.get().ok()? as u64!=size{return None;}
    let mut bytes=vec![0;size as usize];reader.ReadBytes(&mut bytes).ok()?;rgb565(&bytes)
}
fn select(manager:&Manager,source:&str)->WinResult<Option<Session>> {let sessions=manager.GetSessions()?;for i in 0..sessions.Size()? {let s=sessions.GetAt(i)?;if s.SourceAppUserModelId()?.to_string_lossy().to_lowercase().contains(source){return Ok(Some(s));}}Ok(None)}
struct Hooks { session:Session, media:Option<windows::Foundation::EventRegistrationToken>, playback:Option<windows::Foundation::EventRegistrationToken>, timeline:Option<windows::Foundation::EventRegistrationToken> }
impl Hooks {fn new(session:Session,tx:&SyncSender<Event>)->Self {let t=tx.clone();let media=session.MediaPropertiesChanged(&TypedEventHandler::new(move|_,_|{let _=t.try_send(Event::Refresh);Ok(())})).ok();let t=tx.clone();let playback=session.PlaybackInfoChanged(&TypedEventHandler::new(move|_,_|{let _=t.try_send(Event::Refresh);Ok(())})).ok();let t=tx.clone();let timeline=session.TimelinePropertiesChanged(&TypedEventHandler::new(move|_,_|{let _=t.try_send(Event::Refresh);Ok(())})).ok();Self{session,media,playback,timeline}}}
impl Drop for Hooks {fn drop(&mut self){if let Some(t)=self.media{let _=self.session.RemoveMediaPropertiesChanged(t);}if let Some(t)=self.playback{let _=self.session.RemovePlaybackInfoChanged(t);}if let Some(t)=self.timeline{let _=self.session.RemoveTimelinePropertiesChanged(t);}}}
fn refresh(s:&Session,shared:&Shared,last_track:&mut Option<(String,String,String)>,retry:&mut Instant)->WinResult<()> {
    let props=s.TryGetMediaPropertiesAsync()?.get()?;
    let mut status=Status{connected:true,title:props.Title()?.to_string_lossy(),artist:props.Artist()?.to_string_lossy(),album:props.AlbumTitle()?.to_string_lossy(),playing:s.GetPlaybackInfo()?.PlaybackStatus()?==Playback::Playing,..Default::default()};
    if let Ok(t)=s.GetTimelineProperties(){let start=t.StartTime()?.Duration;let end=t.EndTime()?.Duration;let pos=t.Position()?.Duration;status.duration_ms=((end.saturating_sub(start)).max(0)/10_000) as u64;status.position_ms=((pos.saturating_sub(start)).max(0)/10_000) as u64;
        if status.playing && status.duration_ms>0 {if let Ok(updated)=t.LastUpdatedTime(){let now=(epoch() as i128+11_644_473_600)*10_000_000;let delta=now-updated.UniversalTime as i128;if updated.UniversalTime>0 && delta>0 && delta<24*60*60*10_000_000i128{status.position_ms=status.position_ms.saturating_add((delta/10_000) as u64);}}} if status.duration_ms>0{status.position_ms=status.position_ms.min(status.duration_ms);} }
    let key=(status.title.clone(),status.artist.clone(),status.album.clone());let changed=last_track.as_ref()!=Some(&key);let missing=shared.lock().unwrap().cover.is_empty();
    let art=if changed || (missing && retry.elapsed()>Duration::from_secs(10)){*retry=Instant::now();Some(thumbnail(&props).unwrap_or_default())}else{None};
    *last_track=Some(key);publish(shared,status,art);Ok(())
}
pub fn worker(shared:Shared,tx:SyncSender<Event>,rx:Receiver<Event>,source:String){
    if let Err(e)=unsafe{RoInitialize(RO_INIT_MULTITHREADED)} {log(&format!("WinRT initialization: {e}"));return;}
    loop {let manager=match Manager::RequestAsync().and_then(|op|op.get()){Ok(m)=>m,Err(e)=>{log(&format!("Media manager: {e}"));thread::sleep(Duration::from_secs(5));continue;}};
        let t=tx.clone();let _token=manager.SessionsChanged(&TypedEventHandler::new(move|_,_|{let _=t.try_send(Event::Refresh);Ok(())})).ok();let mut hooks:Option<Hooks>=None;let mut last_track=None;let mut retry=Instant::now();let mut event=Event::Refresh;
        loop {match select(&manager,&source){Ok(session)=>{let replaced=match (&hooks,&session){(Some(h),Some(s))=>h.session!=*s,(None,None)=>false,_=>true};if replaced {hooks=session.map(|s|Hooks::new(s,&tx));last_track=None;}
            if let Some(h)=&hooks {if let Event::Action(a)=event{let result=match a{Action::Previous=>h.session.TrySkipPreviousAsync(),Action::Toggle=>h.session.TryTogglePlayPauseAsync(),Action::Next=>h.session.TrySkipNextAsync()}.and_then(|op|op.get());if !matches!(result,Ok(true)){log("Spotify did not accept playback command");}}
                if let Err(e)=refresh(&h.session,&shared,&mut last_track,&mut retry){log(&format!("Media read: {e}"));last_track=None;publish(&shared,Status::default(),Some(vec![]));}
            }else{last_track=None;publish(&shared,Status::default(),Some(vec![]));}},Err(e)=>{log(&format!("Session lookup: {e}"));publish(&shared,Status::default(),Some(vec![]));}}
            match rx.recv_timeout(Duration::from_secs(5)){Ok(e)=>event=e,Err(mpsc::RecvTimeoutError::Timeout)=>event=Event::Refresh,Err(_)=>return}
        }
    }
}
