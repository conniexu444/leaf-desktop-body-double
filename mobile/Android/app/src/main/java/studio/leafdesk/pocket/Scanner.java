package studio.leafdesk.pocket;

import android.app.Activity;
import android.content.Context;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.hardware.camera2.*;
import android.media.ImageReader;
import android.os.Handler;
import android.os.HandlerThread;
import android.util.Size;
import android.view.*;
import android.widget.*;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicBoolean;

final class Scanner extends FrameLayout implements TextureView.SurfaceTextureListener {
    interface Finish { void accept(String link,String reason); }
    private final Finish finish;
    private final TextureView preview;
    private final HandlerThread thread=new HandlerThread("Leaf scanner");
    private final Handler handler;
    private final AtomicBoolean done=new AtomicBoolean();
    private CameraDevice camera;
    private ImageReader frames;
    private Surface surface;
    private long last;
    Scanner(Activity host,Finish finish) {
        super(host);
        this.finish=finish;
        thread.start();handler=new Handler(thread.getLooper());
        setBackgroundColor(0xff153824);
        preview=new TextureView(host);preview.setSurfaceTextureListener(this);
        addView(preview);
        var label=new TextView(host);
        label.setText("Scan Leaf’s pairing code");
        label.setTextSize(20);label.setTextColor(Color.WHITE);label.setGravity(Gravity.CENTER);
        label.setShadowLayer(6,0,2,Color.BLACK);
        addView(label,new LayoutParams(-1,dp(110),Gravity.TOP));
        var guide=new View(host);
        GradientDrawable frame=new GradientDrawable();
        frame.setStroke(dp(4),0xffbcf598);frame.setCornerRadius(dp(24));
        guide.setBackground(frame);
        int width=Math.min(dp(285),getResources().getDisplayMetrics().widthPixels-dp(64));
        addView(guide,new LayoutParams(width,width,Gravity.CENTER));
        Button cancel=new Button(host);
        cancel.setAllCaps(false);cancel.setText("Cancel");cancel.setTextColor(0xff214835);
        var fill=new GradientDrawable();fill.setColor(0xfffffbed);fill.setCornerRadius(dp(30));
        cancel.setBackground(fill);
        cancel.setOnClickListener(v->end(null,"cancelled"));
        var lp=new LayoutParams(dp(145),dp(50),Gravity.BOTTOM|Gravity.CENTER_HORIZONTAL);
        lp.bottomMargin=dp(38);addView(cancel,lp);
    }
    private int dp(int value){return Math.round(value*getResources().getDisplayMetrics().density);}
    private void end(String link,String reason){
        if(done.compareAndSet(false,true))finish.accept(link,reason);
    }
    @Override public void onSurfaceTextureAvailable(SurfaceTexture texture,int w,int h){
        try{
            CameraManager manager=(CameraManager)getContext().getSystemService(Context.CAMERA_SERVICE);
            String cameraName=manager.getCameraIdList()[0];
            for(String id:manager.getCameraIdList()){
                Integer side=manager.getCameraCharacteristics(id).get(CameraCharacteristics.LENS_FACING);
                if(side!=null&&side==CameraCharacteristics.LENS_FACING_BACK){cameraName=id;break;}
            }
            var map=manager.getCameraCharacteristics(cameraName).get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
            Size[] sizes=map.getOutputSizes(ImageFormat.YUV_420_888);
            var available=Arrays.asList(map.getOutputSizes(SurfaceTexture.class));
            Size best=null;
            for(Size candidate:sizes)if(available.contains(candidate) && (best==null||
                    Math.abs(candidate.getWidth()-960)<Math.abs(best.getWidth()-960)))best=candidate;
            if(best==null){end(null,"permission");return;}
            texture.setDefaultBufferSize(best.getWidth(),best.getHeight());
            float scale=(float)best.getHeight()*h/(best.getWidth()*w);
            Matrix transform=new Matrix();
            transform.setScale(Math.max(1,scale),Math.max(1,1/scale),w*.5f,h*.5f);
            preview.setTransform(transform);
            surface=new Surface(texture);
            frames=ImageReader.newInstance(best.getWidth(),best.getHeight(),ImageFormat.YUV_420_888,3);
            frames.setOnImageAvailableListener(this::decode,handler);
            manager.openCamera(cameraName,new CameraDevice.StateCallback(){
                @Override public void onDisconnected(CameraDevice device){device.close();end(null,"permission");}
                @Override public void onError(CameraDevice device,int error){device.close();end(null,"permission");}
                @Override public void onOpened(CameraDevice device){
                    if(done.get()){device.close();return;}
                    camera=device;
                    try {
                        var outputs=Arrays.asList(surface,frames.getSurface());
                        var builder=camera.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);
                        for(Surface s:outputs)builder.addTarget(s);
                        builder.set(CaptureRequest.CONTROL_AF_MODE,CaptureRequest.CONTROL_AF_MODE_CONTINUOUS_PICTURE);
                        camera.createCaptureSession(outputs,new CameraCaptureSession.StateCallback(){
                            @Override public void onConfigured(CameraCaptureSession session){
                                if(done.get()){session.close();return;}
                                try{session.setRepeatingRequest(builder.build(),null,handler);}
                                catch(Exception error){end(null,"permission");}
                            }
                            @Override public void onConfigureFailed(CameraCaptureSession session){end(null,"permission");}
                        },handler);
                    }catch(Exception error){end(null,"permission");}
                }
            },handler);
        }catch(Exception error){end(null,"permission");}
    }
    private void decode(ImageReader reader){
        if(done.get())return;
        try(var frame=reader.acquireLatestImage()){
            long now=android.os.SystemClock.elapsedRealtime();
            if(frame==null||now-last<135)return;
            last=now;
            int w=frame.getWidth(),h=frame.getHeight();
            var plane=frame.getPlanes()[0];
            var buffer=plane.getBuffer();
            byte[] y=new byte[w*h];
            for(int row=0;row<h;row++){
                buffer.position(row*plane.getRowStride());
                buffer.get(y,row*w,w);
            }
            String link=ReadQR.decode(y,w,h);
            if(link!=null)end(link,null);
        }catch(IllegalStateException ignored){}
    }
    void close(){
        done.set(true);
        handler.post(()->{
            if(camera!=null)camera.close();
            if(frames!=null)frames.close();
            if(surface!=null)surface.release();
            thread.quitSafely();
        });
    }
    @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture t){close();return true;}
    @Override public void onSurfaceTextureSizeChanged(SurfaceTexture t,int w,int h){}
    @Override public void onSurfaceTextureUpdated(SurfaceTexture t){}
}
