package studio.leafdesk.pocket;

import android.app.AlarmManager;
import android.app.PendingIntent;
import android.appwidget.AppWidgetManager;
import android.appwidget.AppWidgetProvider;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.BitmapShader;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Shader;
import android.widget.RemoteViews;
import java.io.IOException;
import java.io.InputStream;
import org.json.JSONObject;

public final class LeafWidget extends AppWidgetProvider {
    private static final String CHANGE="studio.leafdesk.pocket.GARDEN_CHANGE";
    private static final String KEY="garden.v1";
    private static long now(){return System.currentTimeMillis()/1000;}
    private static SharedPreferences preferences(Context c){
        return c.getSharedPreferences("garden",Context.MODE_PRIVATE);
    }

    static void save(Context c,JSONObject state){
        WidgetDay day=WidgetDay.from(state,now());
        if(day==null)return;
        var prefs=preferences(c);
        String cached=day.encode();
        if(cached.equals(prefs.getString(KEY,null)))return;
        prefs.edit().putString(KEY,cached).apply();
        refresh(c);
    }
    static void clear(Context c){
        if(!preferences(c).contains(KEY))return;
        preferences(c).edit().remove(KEY).apply();
        refresh(c);
    }
    private static void refresh(Context c){
        AppWidgetManager manager=AppWidgetManager.getInstance(c);
        if(manager==null)return;
        int[] ids=manager.getAppWidgetIds(new ComponentName(c,LeafWidget.class));
        if(ids.length>0)render(c,manager,ids);
    }
    @Override public void onUpdate(Context c,AppWidgetManager manager,int[] ids){
        if(ids.length>0)render(c,manager,ids);
    }
    @Override public void onReceive(Context c,Intent intent){
        if(CHANGE.equals(intent.getAction()))refresh(c);
        else super.onReceive(c,intent);
    }
    @Override public void onDisabled(Context c){schedule(c,Long.MAX_VALUE);}

    // No exact alarm or background service. The OS can defer this request to
    // save battery, and the regular provider callback is always a fallback.
    private static void schedule(Context c,long stamp){
        AlarmManager alarms=c.getSystemService(AlarmManager.class);
        if(alarms==null)return;
        PendingIntent change=PendingIntent.getBroadcast(c,1,new Intent(c,LeafWidget.class).setAction(CHANGE),
                PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
        if(stamp==Long.MAX_VALUE)alarms.cancel(change);
        else alarms.set(AlarmManager.RTC,stamp*1000,change);
    }

    private static void render(Context c,AppWidgetManager manager,int[] ids){
        WidgetDay day=WidgetDay.read(preferences(c).getString(KEY,null));
        long time=now();
        RemoteViews views=new RemoteViews(c.getPackageName(),R.layout.leaf_widget);
        try(InputStream stream=c.getAssets().open("Garden.dat")){
            int frame=day.frame(time);
            byte[] png=WidgetDay.png(stream,frame);
            Bitmap source=BitmapFactory.decodeByteArray(png,0,png.length);
            if(source==null)throw new IOException("Invalid Leaf frame");
            Bitmap result=Bitmap.createBitmap(240,240,Bitmap.Config.ARGB_8888);
            Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
            paint.setShader(new BitmapShader(source,Shader.TileMode.CLAMP,Shader.TileMode.CLAMP));
            new Canvas(result).drawRoundRect(0,0,240,240,48,48,paint);
            views.setImageViewBitmap(R.id.garden,result);
            String[] activities=c.getResources().getStringArray(R.array.activities);
            String[] skies=c.getResources().getStringArray(R.array.skies);
            views.setContentDescription(R.id.garden,c.getString(R.string.tile_description,
                    activities[frame%activities.length],skies[frame/activities.length%skies.length]));
        }catch(IOException unavailable){
            views.setImageViewResource(R.id.garden,R.drawable.leaf_preview);
        }
        Intent open=new Intent(c,LeafActivity.class).setAction(Intent.ACTION_MAIN)
                .addCategory(Intent.CATEGORY_LAUNCHER)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK|Intent.FLAG_ACTIVITY_SINGLE_TOP);
        views.setOnClickPendingIntent(R.id.garden,PendingIntent.getActivity(c,0,open,
                PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT));
        manager.updateAppWidget(ids,views);
        schedule(c,day.nextChange(time));
    }
}
