package studio.leafdesk.pocket;

import android.app.Application;
import android.appwidget.AppWidgetManager;
import android.content.ComponentName;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.drawable.BitmapDrawable;
import android.widget.ImageView;
import java.io.FileOutputStream;
import org.json.JSONObject;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.GraphicsMode;
import static org.robolectric.Shadows.shadowOf;
import static org.junit.Assert.*;

/** Exercise the actual provider and RemoteViews, using the compiled APK's resources. */
@RunWith(RobolectricTestRunner.class)
@Config(sdk=35)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
public class AndroidWidgetTest {
    @Test public void squareTileAndTap() throws Exception {
        Application app=RuntimeEnvironment.getApplication();
        AppWidgetManager manager=AppWidgetManager.getInstance(app);
        var system=shadowOf(manager);
        int id=system.createWidget(LeafWidget.class,R.layout.leaf_widget);
        assertTrue(id>0);
        long t=System.currentTimeMillis()/1000;
        JSONObject paired=new JSONObject("{\"sky\":{\"weather\":1,\"rise\":435,\"set\":990,\"fresh\":1},"+
                "\"activities\":[["+(t-5)+","+(t+1800)+",1]],\"title\":\"private\",\"key\":\"secret\"}");
        LeafWidget.save(app,paired);
        String snapshot=app.getSharedPreferences("garden",Context.MODE_PRIVATE).getString("garden.v1","");
        assertFalse(snapshot.contains("secret")||snapshot.contains("private"));
        assertEquals(1,WidgetDay.read(snapshot).activity(t));
        new LeafWidget().onUpdate(app,manager,new int[]{id});
        ImageView tile=system.getViewFor(id).findViewById(R.id.garden);
        assertTrue(tile.hasOnClickListeners());
        assertEquals("Leaf working on a laptop with scattered clouds",tile.getContentDescription().toString());
        Bitmap image=((BitmapDrawable)tile.getDrawable()).getBitmap();
        assertEquals(240,image.getWidth());
        assertEquals(240,image.getHeight());
        assertEquals(0,image.getPixel(0,0)>>>24);
        assertEquals(255,image.getPixel(120,120)>>>24);
        String capture=System.getProperty("leaf.output");
        if(capture!=null)try(var out=new FileOutputStream(capture)){
            assertTrue(image.compress(Bitmap.CompressFormat.PNG,100,out));
        }
        assertTrue(tile.performClick());
        assertEquals(new ComponentName(app,LeafActivity.class),shadowOf(app).getNextStartedActivity().getComponent());
        LeafWidget.clear(app);
        assertFalse(app.getSharedPreferences("garden",Context.MODE_PRIVATE).contains("garden.v1"));
        new LeafWidget().onDisabled(app);
    }
}
