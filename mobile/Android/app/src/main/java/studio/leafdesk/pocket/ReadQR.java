package studio.leafdesk.pocket;

import com.google.zxing.BinaryBitmap;
import com.google.zxing.PlanarYUVLuminanceSource;
import com.google.zxing.ReaderException;
import com.google.zxing.common.HybridBinarizer;
import com.google.zxing.qrcode.QRCodeReader;

final class ReadQR {
    static String decode(byte[] data,int width,int height) {
        var y=new PlanarYUVLuminanceSource(data,width,height,0,0,width,height,false);
        try {
            return new QRCodeReader().decode(new BinaryBitmap(new HybridBinarizer(y))).getText();
        } catch(ReaderException ignored){return null;}
    }
}
