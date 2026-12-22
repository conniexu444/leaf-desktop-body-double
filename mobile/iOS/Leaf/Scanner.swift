import SwiftUI
import AVFoundation

struct Scanner:UIViewControllerRepresentable {
    let close:(String?)->Void
    func makeUIViewController(context:Context)->Camera {
        let camera=Camera()
        camera.finish=close
        return camera
    }
    func updateUIViewController(_ camera:Camera,context:Context){}
}

final class Camera:UIViewController,AVCaptureMetadataOutputObjectsDelegate {
    private let session=AVCaptureSession()
    private let capture=DispatchQueue(label:"Leaf camera")
    private lazy var preview=AVCaptureVideoPreviewLayer(session:session)
    var finish:((String?)->Void)?
    private let framing=UIView()

    override func viewDidLoad(){
        super.viewDidLoad()
        view.backgroundColor = .black
        preview.videoGravity = .resizeAspectFill
        view.layer.addSublayer(preview)
        framing.layer.borderWidth=4
        framing.layer.borderColor=UIColor(red:0.72,green:0.95,blue:0.59,alpha:1).cgColor
        framing.layer.cornerRadius=25
        framing.isUserInteractionEnabled=false
        view.addSubview(framing)

        var config=UIButton.Configuration.filled()
        config.title="Cancel"
        config.cornerStyle = .capsule
        config.baseForegroundColor=UIColor(red:0.12,green:0.29,blue:0.20,alpha:1)
        config.baseBackgroundColor=UIColor(red:1,green:0.99,blue:0.93,alpha:1)
        let button=UIButton(configuration:config,primaryAction:UIAction { [weak self] _ in self?.finish?(nil) })
        let label=UILabel()
        label.text="Scan Leaf’s pairing code"
        label.textColor = .white
        label.textAlignment = .center
        label.font = .preferredFont(forTextStyle:.headline)
        label.layer.shadowOpacity=1
        label.layer.shadowRadius=4
        for v in [label,button] {v.translatesAutoresizingMaskIntoConstraints=false;view.addSubview(v)}
        NSLayoutConstraint.activate([
            button.centerXAnchor.constraint(equalTo:view.centerXAnchor),
            button.bottomAnchor.constraint(equalTo:view.safeAreaLayoutGuide.bottomAnchor,constant:-36),
            button.heightAnchor.constraint(equalToConstant:50),
            button.widthAnchor.constraint(equalToConstant:145),
            label.centerXAnchor.constraint(equalTo:view.centerXAnchor),
            label.topAnchor.constraint(equalTo:view.safeAreaLayoutGuide.topAnchor,constant:52)
        ])
        let output=AVCaptureMetadataOutput()
        guard let camera=AVCaptureDevice.default(for:.video),let input=try? AVCaptureDeviceInput(device:camera),
              session.canAddInput(input),session.canAddOutput(output) else {
            DispatchQueue.main.async { [weak self] in self?.finish?(nil) }
            return
        }
        session.addInput(input)
        session.addOutput(output)
        output.setMetadataObjectsDelegate(self,queue:.main)
        output.metadataObjectTypes=[.qr]
        capture.async { [session] in session.startRunning() }
    }
    override func viewDidLayoutSubviews() {
        super.viewDidLayoutSubviews()
        preview.frame=view.bounds
        let side=min(view.bounds.width*0.72,view.bounds.height*0.55)
        framing.frame=CGRect(x:view.bounds.midX-side/2,y:view.bounds.midY-side/2,width:side,height:side)
    }
    override func viewWillDisappear(_ animated:Bool) {
        super.viewWillDisappear(animated)
        capture.async { [session] in session.stopRunning() }
    }
    func metadataOutput(_ output:AVCaptureMetadataOutput,didOutput metadataObjects:[AVMetadataObject],
                        from connection:AVCaptureConnection) {
        guard let qr=metadataObjects.first as? AVMetadataMachineReadableCodeObject,
              let value=qr.stringValue else {return}
        finish?(value)
        finish=nil
    }
}
