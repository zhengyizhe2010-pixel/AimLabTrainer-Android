// Local signing step for offline AimLab builds. The key never enters the kit.
import com.android.apksig.ApkSigner;
import com.android.apksig.ApkVerifier;
import java.io.File;
import java.io.FileInputStream;
import java.security.KeyStore;
import java.security.PrivateKey;
import java.security.cert.X509Certificate;
import java.util.List;
import java.util.Arrays;
import java.util.zip.ZipFile;

public final class StudioSign {
    public static void main(String[] args) throws Exception {
        if (args.length != 3) throw new IllegalArgumentException("Expected input APK, output APK and keystore");
        File in=new File(args[0]), out=new File(args[1]);
        try(ZipFile apk=new ZipFile(in)){
            if(apk.getEntry("lib/arm64-v8a/libloft.so")==null ||
               apk.getEntry("assets/9.wav")==null || apk.getEntry("META-INF/MANIFEST.MF")!=null)
                throw new IllegalArgumentException("Expected the unsigned AimLab Studio staging build");
        }
        KeyStore ks=KeyStore.getInstance("PKCS12");
        char[] password=System.getenv("LOFT_STORE_PASS").toCharArray();
        try(FileInputStream input=new FileInputStream(args[2])){ks.load(input,password);}
        String alias=ks.aliases().nextElement();
        PrivateKey key=(PrivateKey)ks.getKey(alias,password);
        Arrays.fill(password,'\0');
        X509Certificate cert=(X509Certificate)ks.getCertificate(alias);
        ApkSigner.SignerConfig identity=new ApkSigner.SignerConfig.Builder("studio",key,List.of(cert)).build();
        new ApkSigner.Builder(List.of(identity)).setInputApk(in).setOutputApk(out).setMinSdkVersion(26)
          .setV1SigningEnabled(true).setV2SigningEnabled(true).setV3SigningEnabled(true)
          .setV4SigningEnabled(false).build().sign();
        ApkVerifier.Result report=new ApkVerifier.Builder(out).build().verify();
        if(!report.isVerified() || !report.isVerifiedUsingV2Scheme() || !report.isVerifiedUsingV3Scheme()
          || !report.getSignerCertificates().contains(cert))throw new IllegalStateException(report.getErrors().toString());
        System.out.println("AimLab Studio package and signing identity verified by apksig (v2 and v3).");
    }
}
