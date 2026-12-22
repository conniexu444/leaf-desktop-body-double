package studio.leafdesk.pocket;

import java.io.DataInputStream;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.time.Instant;
import java.time.ZoneId;
import java.time.ZonedDateTime;
import java.util.ArrayList;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** The widget gets a deliberately small, numeric, local snapshot. */
final class WidgetDay {
    static final int COUNT=4*6*7*11;
    long updated;
    int rise, set, weather;
    private final ArrayList<long[]> tasks=new ArrayList<>();

    static WidgetDay from(JSONObject state,long now) {
        JSONObject sky=state.optJSONObject("sky");
        if(sky==null)return null;
        WidgetDay day=new WidgetDay();
        day.updated=now/1800*1800;
        day.rise=sky.optInt("rise",-1);
        day.set=sky.optInt("set",-1);
        day.weather=sky.optInt("fresh",1)==0?0:sky.optInt("weather",-1);
        if(day.rise<=0||day.rise>=day.set||day.set>=1440||day.weather<0||day.weather>6)return null;
        day.add(state.optJSONArray("activities"));
        return day;
    }
    private void add(JSONArray rows) {
        if(rows==null)return;
        for(int i=0;i<Math.min(32,rows.length());i++){
            JSONArray row=rows.optJSONArray(i);
            if(row==null||row.length()!=3)continue;
            long start=row.optLong(0),end=row.optLong(1),id=row.optLong(2);
            if(start>=1700000000L&&start<end&&end<=4294967295L&&id>0&&id<=10)
                tasks.add(new long[]{start,end,id});
        }
    }
    String encode(){
        JSONArray rows=new JSONArray();
        for(long[] t:tasks)rows.put(new JSONArray().put(t[0]).put(t[1]).put(t[2]));
        return new JSONArray().put(updated).put(rise).put(set).put(weather).put(rows).toString();
    }
    static WidgetDay read(String stored) {
        if(stored==null)return new WidgetDay();
        try {
            JSONArray fields=new JSONArray(stored);
            WidgetDay day=new WidgetDay();
            day.updated=fields.getLong(0);
            day.rise=fields.getInt(1);
            day.set=fields.getInt(2);
            day.weather=fields.getInt(3);
            if(day.weather<0||day.weather>6||day.rise<=0||day.rise>=day.set||day.set>=1440)return new WidgetDay();
            day.add(fields.getJSONArray(4));
            return day;
        }catch(JSONException invalid){return new WidgetDay();}
    }

    int activity(long stamp){
        long[] best=null;
        for(long[] t:tasks){
            if(stamp<t[0]||stamp>=t[1])continue;
            if(best==null||t[0]>best[0]||(t[0]==best[0]&&(t[1]<best[1]||(t[1]==best[1]&&t[2]<best[2]))))
                best=t;
        }
        return best==null?0:(int)best[2];
    }
    int frame(long stamp){
        ZoneId zone=ZoneId.systemDefault();
        ZonedDateTime date=Instant.ofEpochSecond(stamp).atZone(zone);
        int minute=date.getHour()*60+date.getMinute();
        int season=date.getMonthValue()%12/3;
        long age=stamp-updated;
        boolean recent=age>=0&&age<36*3600;
        int w=recent&&age<3*3600?weather:0;
        int kind=recent?activity(stamp):0;
        int r=rise,s=set;
        if(!recent||!date.toLocalDate().equals(Instant.ofEpochSecond(updated).atZone(zone).toLocalDate())){
            r=360;
            s=1080;
        }
        int light=minute<r-40||minute>=s+40?0:minute<r+40?1:
                minute<r+(s-r)/3?2:minute<s-(s-r)/3?3:minute<s-40?4:5;
        return ((season*6+light)*7+w)*11+kind;
    }
    // Only request an extra update at an upcoming activity edge. Android's
    // regular widget delivery handles the longer gaps and daylight changes.
    long nextChange(long now) {
        long next=Long.MAX_VALUE;
        for(long[] t:tasks)for(int i=0;i<2;i++)
            if(t[i]>now && t[i]<=now+86400 && t[i]<next && t[i]<updated+36*3600)next=t[i];
        return next;
    }
    static byte[] png(InputStream input,int index)throws IOException{
        if(index<0||index>=COUNT)throw new IOException("Missing frame");
        DataInputStream in=new DataInputStream(input);
        if(in.readInt()!=0x4c454146||Integer.reverseBytes(in.readInt())!=COUNT)throw new IOException("Wrong catalog");
        skip(in,32+index*4);
        int a=Integer.reverseBytes(in.readInt()),b=Integer.reverseBytes(in.readInt());
        if(a<40+(COUNT+1)*4||b<=a||b-a>=262144)throw new IOException("Invalid frame");
        skip(in,a-48-index*4);
        byte[] bytes=new byte[b-a];
        in.readFully(bytes);
        return bytes;
    }
    private static void skip(InputStream in,int remaining)throws IOException {
        while(remaining>0){
            int n=(int)in.skip(remaining);
            if(n==0){if(in.read()==-1)throw new EOFException();n=1;}
            remaining-=n;
        }
    }
}
