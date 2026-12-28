#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <esp_ota_ops.h>

// Runs before gameplay, on the private AP only. No motor, game or relay tasks.
// The marker catches mix-ups, not malicious images. Only use trusted builds.
class GameUpdate {
    static constexpr const char* marker="@XmasBox-QTPyS2-OTA-v1";
    const esp_partition_t* slot=nullptr;
    esp_ota_handle_t handle{};
    bool writing=false, staged=false, done=false, found=false;
    size_t expected=0, received=0, match=0;
    void cancel() {
        if (writing) esp_ota_abort(handle);
        writing=staged=false;
    }
    static bool local(WebServer& s) {
        String host=s.hostHeader();
        return host=="192.168.4.1" || host=="192.168.4.1:80";
    }
    void part(WebServer& s,const char* token) {
        auto& file=s.upload();
        if (!local(s) || s.header("X-Box")!=token) return;
        switch(file.status) {
        case UPLOAD_FILE_START:
            cancel();
            expected=s.header("X-Size").toInt();
            received=match=0;
            found=false;
            if (file.name!="app" || !file.filename.endsWith(".bin") ||
                expected<65536 || expected>slot->size) return;
            writing=esp_ota_begin(slot,expected,&handle)==ESP_OK;
            break;
        case UPLOAD_FILE_WRITE:
            if (!writing) return;
            if (file.currentSize>expected-received ||
                (!received && (file.currentSize<24 || file.buf[0]!=0xe9 ||
                 file.buf[12]!=2 || file.buf[13]!=0))) { cancel(); return; }
            for (size_t i=0;!found && i<file.currentSize;i++) {
                uint8_t b=file.buf[i];
                match=(b==marker[match]) ? match+1 : size_t(b=='@');
                found=!marker[match];
            }
            if (file.currentSize && esp_ota_write(handle,file.buf,file.currentSize)!=ESP_OK) {
                cancel(); return;
            }
            received+=file.currentSize;
            break;
        case UPLOAD_FILE_END:
            if (!writing || received!=expected || !found) { cancel(); return; }
            writing=false;
            staged=esp_ota_end(handle)==ESP_OK;
            break;
        default: cancel();
        }
    }
public:
    void serve(WebServer& s,const char* token) {
        slot=esp_ota_get_next_update_partition(nullptr);
        const char* names[]={"X-Box","X-Size"};
        s.collectHeaders(names,2);
        s.on("/",HTTP_GET,[&] {
            s.sendHeader("Cache-Control","no-store");
            s.sendHeader("X-Frame-Options","DENY");
            if (!local(s)) { s.send(400,"text/plain","Use http://192.168.4.1/"); return; }
            if (!slot || slot->size!=0x1e0000) {
                s.send(503,"text/plain","Needs USB setup with Minimal SPIFFS."); return;
            }
            String page=R"HTML(<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Christmas Whack-a-Mole update</title><style>body{font:18px/1.5 system-ui;color:#103631;margin:8% auto;padding:16px;max-width:28em}
button,input{font:inherit;max-width:100%}button{background:#006959;color:white;border:0;border-radius:12px;padding:14px;margin-top:22px}</style>
<h1>Christmas Whack-a-Mole update</h1><p>Installed build: )HTML";
            page+="Wild Rally 2 · public build / " __DATE__ " " __TIME__;
            page+=R"HTML(</p><p>Use only a trusted build for this box. Keep the box powered and this page open.</p>
<input type=file id=f><br><button id=b>Install update</button><p role=status id=msg></p>
<script>
const file=document.querySelector('#f'),button=document.querySelector('#b'),statusLine=document.querySelector('#msg');
button.onclick=async()=>{
 const a=file.files[0];
 if(!a||!a.name.endsWith('.bin')||a.size<65536||a.size>1966080){statusLine.textContent='Choose the game .bin file.';return}
 button.disabled=file.disabled=true;
 statusLine.textContent='Installing. Keep the power on and this screen open.';
 const data=new FormData();data.append('app',a);
 try{
 const r=await fetch('/install',{method:'POST',headers:{'X-Box':')HTML";
            page+=token;
            page+=R"HTML(','X-Size':String(a.size)},body:data});
 statusLine.textContent=await r.text();
 if(!r.ok) button.disabled=file.disabled=false;
 }catch(e){statusLine.textContent='Connection lost. Wait two minutes, then check the installed build before retrying.'}
};
</script><!--)HTML";
            page+=marker;
            page+="-->";
            s.send(200,"text/html",page);
        });
        s.on("/install",HTTP_POST,[&] {
            if (!local(s) || s.header("X-Box")!=token || !staged ||
                esp_ota_set_boot_partition(slot)!=ESP_OK) {
                cancel();
                s.send(400,"text/plain","Update failed. Check the file and try again."); return;
            }
            done=true;
            s.send(200,"text/plain","Update installed. Restarting now. Leave the buttons released.");
        },[&] { if (slot && slot->size==0x1e0000) part(s,token); });
        s.begin();
        const uint32_t start=millis();
        while (!done && (millis()-start<600000 || writing)) {
            s.handleClient();
            delay(2);
        }
        cancel();
        delay(2000);
        s.stop();
    }
};
