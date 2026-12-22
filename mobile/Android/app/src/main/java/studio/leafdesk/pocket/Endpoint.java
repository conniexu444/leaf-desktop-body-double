package studio.leafdesk.pocket;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Only the controller on a private IPv4 network or the Leaf access point. */
final class Endpoint {
    private static final Pattern FORMAT=Pattern.compile(
        "^http://([0-9.]+)(:8787)?/#([a-fA-F0-9]{32})$");
    private final String origin;
    private final String secret;

    private Endpoint(String origin,String secret){
        this.origin=origin;
        this.secret=secret;
    }
    static Endpoint parse(String raw){
        if(raw==null || raw.length()>100)return null;
        Matcher m=FORMAT.matcher(raw.trim());
        if(!m.matches())return null;
        String host=m.group(1);
        String[] parts=host.split("\\.",-1);
        if(parts.length!=4)return null;
        for(String part:parts){
            if(part.isEmpty()||part.length()>3||part.length()>1&&part.startsWith("0")||Integer.parseInt(part)>255)
                return null;
        }
        int a=Integer.parseInt(parts[0]),b=Integer.parseInt(parts[1]);
        if(!(a==10||a==192&&b==168||a==172&&b>=16&&b<=31))return null;
        boolean direct=m.group(2)==null;
        if(direct&&!host.equals("192.168.4.1"))return null;
        return new Endpoint("http://"+host+(direct?"":":8787"),m.group(3));
    }

    static final class Result {
        final int status;
        final String text;
        Result(int status,String text){this.status=status;this.text=text;}
    }
    Result request(String path,String body) throws Exception {
        if(body==null ? !path.equals("state")&&!path.equals("calendars") : !path.equals("action"))
            throw new IllegalArgumentException("Unknown Leaf request");
        HttpURLConnection c=(HttpURLConnection)new URL(origin+"/api/"+path).openConnection();
        try{
            c.setConnectTimeout(4500);
            c.setReadTimeout(6000);
            c.setInstanceFollowRedirects(false);
            c.setUseCaches(false);
            c.setRequestProperty("Authorization","Bearer "+secret);
            if(body!=null){
                byte[] bytes=body.getBytes(StandardCharsets.UTF_8);
                c.setRequestMethod("POST");
                c.setDoOutput(true);
                c.setFixedLengthStreamingMode(bytes.length);
                c.setRequestProperty("Content-Type","application/json");
                try(var stream=c.getOutputStream()){stream.write(bytes);}
            }
            int status=c.getResponseCode();
            if(status!=200)return new Result(status,"{}");
            try(InputStream input=c.getInputStream()){
                ByteArrayOutputStream bytes=new ByteArrayOutputStream();
                byte[] chunk=new byte[2048];
                int count;
                while((count=input.read(chunk))!=-1){
                    if(bytes.size()+count>131072)throw new IllegalArgumentException("Reply too large");
                    bytes.write(chunk,0,count);
                }
                return new Result(status,new String(bytes.toByteArray(),StandardCharsets.UTF_8));
            }
        }finally{c.disconnect();}
    }
}
