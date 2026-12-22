package studio.leafdesk.pocket;

import android.Manifest;
import android.app.Activity;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.os.Build;
import android.os.Bundle;
import android.util.Base64;
import android.view.View;
import android.view.WindowInsets;
import android.webkit.*;
import android.widget.FrameLayout;
import java.io.ByteArrayInputStream;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONObject;

public final class LeafActivity extends Activity {
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private FrameLayout root;
    private WebView page;
    private PrivateLink store;
    private Endpoint current;
    private Scanner camera;
    private int scanID=-1;

    @Override protected void onCreate(Bundle state){
        super.onCreate(state);
        store=new PrivateLink(this);
        worker.execute(()->{
            current=store.read();
            if(current==null)LeafWidget.clear(LeafActivity.this);
        });
        root=new FrameLayout(this);
        root.setBackgroundColor(Color.rgb(246,247,235));
        setContentView(root);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR|View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
        if(Build.VERSION.SDK_INT>=35)root.setOnApplyWindowInsetsListener((v,insets)->{
            var pads=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout()|WindowInsets.Type.ime());
            v.setPadding(pads.left,pads.top,pads.right,pads.bottom);
            return insets;
        });
        page=new WebView(this);
        root.addView(page);
        WebSettings settings=page.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        page.setBackgroundColor(Color.rgb(246,247,235));
        page.setWebChromeClient(new WebChromeClient());
        page.addJavascriptInterface(new Bridge(),"LeafDevice");
        page.setWebViewClient(new WebViewClient(){
            @Override public boolean shouldOverrideUrlLoading(WebView view,WebResourceRequest request){return true;}
            @Override public WebResourceResponse shouldInterceptRequest(WebView view,WebResourceRequest request){
                var url=request.getUrl();
                if("https".equals(url.getScheme()) && "api.open-meteo.com".equals(url.getHost())
                        && !request.isForMainFrame() && "GET".equals(request.getMethod()))return null;
                return new WebResourceResponse("text/plain","UTF-8",new ByteArrayInputStream(new byte[0]));
            }
        });
        try(var html=getAssets().open("Leaf.html")){
            var buf=new java.io.ByteArrayOutputStream();
            byte[] bytes=new byte[8192];
            int n;
            while((n=html.read(bytes))!=-1)buf.write(bytes,0,n);
            page.loadDataWithBaseURL("https://leaf.localhost/",buf.toString("UTF-8"),"text/html","UTF-8",null);
        }catch(Exception e){throw new IllegalStateException("Missing Leaf assets",e);}
    }

    private final class Bridge {
        @JavascriptInterface public void post(String raw){
            if(raw==null||raw.length()>16384)return;
            worker.execute(()->{
                int id=-1;
                try{
                    JSONObject data=new JSONObject(raw);
                    id=data.getInt("id");
                    switch(data.getString("method")){
                        case "saved": reply(id,new JSONObject().put("paired",current!=null));return;
                        case "forget":store.clear();current=null;LeafWidget.clear(LeafActivity.this);reply(id,new JSONObject());return;
                        case "link":pair(id,data.optString("url"));return;
                        case "scan":
                            int ticket=id;
                            runOnUiThread(()->scan(ticket));return;
                        case "background":runOnUiThread(()->moveTaskToBack(true));reply(id,new JSONObject());return;
                        case "api":
                            if(current==null){reply(id,new JSONObject().put("status",401));return;}
                            JSONObject body=data.optJSONObject("body");
                            var res=current.request(data.getString("path"),body==null?null:body.toString());
                            JSONObject result=new JSONObject(res.text);
                            if(res.status==200)LeafWidget.save(LeafActivity.this,result);
                            reply(id,new JSONObject().put("status",res.status).put("result",result));return;
                        default: reply(id,new JSONObject().put("status",400));
                    }
                }catch(Exception e){fail(id,"offline");}
            });
        }
    }
    private void reply(int id,JSONObject object){
        String data=Base64.encodeToString(object.toString().getBytes(StandardCharsets.UTF_8),Base64.NO_WRAP);
        runOnUiThread(()->{
            if(!isDestroyed())page.evaluateJavascript("window.leafResult("+id+",'"+data+"')",null);
        });
    }
    private void fail(int id,String kind){
        try{reply(id,new JSONObject().put("status",503).put(kind,true));}catch(Exception ignored){}
    }
    private void pair(int id,String link){
        try{
            Endpoint target=Endpoint.parse(link);
            if(target==null){fail(id,"invalid");return;}
            var response=target.request("state",null);
            JSONObject state=new JSONObject(response.text);
            if(response.status!=200||!state.has("board")||!state.has("sky")||!state.has("calendar")){
                fail(id,"offline");return;
            }
            store.save(link);
            current=target;
            LeafWidget.save(this,state);
            reply(id,new JSONObject().put("paired",true).put("state",state));
        }catch(Exception error){fail(id,"offline");}
    }
    private void scan(int id){
        if(isDestroyed()||scanID!=-1){fail(id,"cancelled");return;}
        scanID=id;
        if(checkSelfPermission(Manifest.permission.CAMERA)==PackageManager.PERMISSION_GRANTED)openCamera();
        else requestPermissions(new String[]{Manifest.permission.CAMERA},1);
    }
    @Override public void onRequestPermissionsResult(int code,String[] p,int[] grants){
        super.onRequestPermissionsResult(code,p,grants);
        if(code!=1||scanID==-1)return;
        if(grants.length>0&&grants[0]==PackageManager.PERMISSION_GRANTED)openCamera();
        else finishScan(null,"permission");
    }
    private void openCamera(){
        camera=new Scanner(this,(link,reason)->runOnUiThread(()->finishScan(link,reason)));
        root.addView(camera);
    }
    private void finishScan(String link,String reason){
        if(scanID==-1)return;
        int id=scanID;
        scanID=-1;
        if(camera!=null){camera.close();root.removeView(camera);camera=null;}
        if(link==null)fail(id,reason);
        else worker.execute(()->pair(id,link));
    }
    @Override protected void onPause(){
        if(camera!=null)finishScan(null,"cancelled");
        page.onPause();super.onPause();
    }
    @Override protected void onResume(){super.onResume();page.onResume();}
    @Override public void onBackPressed(){
        if(scanID!=-1)finishScan(null,"cancelled");
        else page.evaluateJavascript("window.leafBack()",null);
    }
    @Override protected void onDestroy(){
        worker.shutdownNow();
        page.removeJavascriptInterface("LeafDevice");page.destroy();
        super.onDestroy();
    }
}
