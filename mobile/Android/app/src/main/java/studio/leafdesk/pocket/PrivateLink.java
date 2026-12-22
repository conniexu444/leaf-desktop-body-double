package studio.leafdesk.pocket;

import android.content.Context;
import android.content.SharedPreferences;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Base64;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

/** Device-only secret storage. Neither the camera nor web UI gets a saved key. */
final class PrivateLink {
    private static final String ALIAS="leaf.pairing";
    private final SharedPreferences prefs;
    PrivateLink(Context context){prefs=context.getSharedPreferences("pairing",Context.MODE_PRIVATE);}

    private SecretKey key() throws Exception {
        KeyStore store=KeyStore.getInstance("AndroidKeyStore");
        store.load(null);
        if(store.containsAlias(ALIAS))return (SecretKey)store.getKey(ALIAS,null);
        KeyGenerator gen=KeyGenerator.getInstance("AES","AndroidKeyStore");
        gen.init(new KeyGenParameterSpec.Builder(ALIAS,KeyProperties.PURPOSE_ENCRYPT|KeyProperties.PURPOSE_DECRYPT)
            .setBlockModes(KeyProperties.BLOCK_MODE_GCM).setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE).build());
        return gen.generateKey();
    }
    Endpoint read(){
        if(!prefs.contains("secret"))return null;
        try{
            byte[] nonce=Base64.decode(prefs.getString("nonce",""),Base64.NO_WRAP);
            byte[] bytes=Base64.decode(prefs.getString("secret",""),Base64.NO_WRAP);
            Cipher cipher=Cipher.getInstance("AES/GCM/NoPadding");
            cipher.init(Cipher.DECRYPT_MODE,key(),new GCMParameterSpec(128,nonce));
            return Endpoint.parse(new String(cipher.doFinal(bytes),StandardCharsets.UTF_8));
        }catch(Exception e){clear();return null;}
    }
    void save(String raw) throws Exception {
        Cipher cipher=Cipher.getInstance("AES/GCM/NoPadding");
        cipher.init(Cipher.ENCRYPT_MODE,key());
        byte[] bytes=cipher.doFinal(raw.getBytes(StandardCharsets.UTF_8));
        boolean ok=prefs.edit()
            .putString("secret",Base64.encodeToString(bytes,Base64.NO_WRAP))
            .putString("nonce",Base64.encodeToString(cipher.getIV(),Base64.NO_WRAP)).commit();
        if(!ok)throw new java.io.IOException("Unable to remember this Leaf");
    }
    void clear(){prefs.edit().clear().apply();}
}
