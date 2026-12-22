import com.android.apksig.*;
import java.nio.file.*;
import java.security.*;
import java.security.cert.X509Certificate;
import java.util.List;

class PackageAndroid {
  public static void main(String[] args) throws Exception {
    KeyStore ks=KeyStore.getInstance("PKCS12");
    char[] password=System.getenv("LEAF_BUILD_PASSWORD").toCharArray();
    try(var input=Files.newInputStream(Path.of(args[0]))){ks.load(input,password);}
    var signer=new ApkSigner.SignerConfig.Builder("Leaf", (PrivateKey)ks.getKey("leaf",password),
        List.of((X509Certificate)ks.getCertificate("leaf"))).build();
    var target=Path.of(args[2]).toFile();
    new ApkSigner.Builder(List.of(signer)).setMinSdkVersion(26).setInputApk(Path.of(args[1]).toFile())
        .setOutputApk(target).setV1SigningEnabled(false).setV2SigningEnabled(true)
        .setV3SigningEnabled(true).build().sign();
    var result=new ApkVerifier.Builder(target).build().verify();
    if(!result.isVerified() || !result.isVerifiedUsingV2Scheme())throw new Exception(result.getErrors().toString());
    System.out.println("APK verified (v2/v3): "+result.isVerifiedUsingV2Scheme()+"/"+result.isVerifiedUsingV3Scheme());
  }
}
