import PDFKit
import AppKit
// strip pdf out.png page:x0:x1:y0:y1 (fractions from the top left) ...
let a=CommandLine.arguments
let d=PDFDocument(url:URL(fileURLWithPath:a[1]))!; let W=1150.0
struct S{let p:PDFPage;let x0,x1,y0,y1:Double;let sc:Double;let h:Double}
let ss:[S]=a[3...].map{ s in let f=s.split(separator:":").map{Double($0)!}; let p=d.page(at:Int(f[0])-1)!; let b=p.bounds(for:.mediaBox)
 let sc=W/(Double(b.width)*(f[2]-f[1])); return S(p:p,x0:f[1],x1:f[2],y0:f[3],y1:f[4],sc:sc,h:Double(b.height)*(f[4]-f[3])*sc)}
let H=ss.reduce(0){$0+$1.h+8}
let r=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:Int(W),pixelsHigh:Int(H),bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
let c=NSGraphicsContext(bitmapImageRep:r)!.cgContext
c.setFillColor(CGColor(red:0.6,green:0.8,blue:1,alpha:1)); c.fill(CGRect(x:0,y:0,width:W,height:H))
var y=H
for s in ss { y-=s.h; let b=s.p.bounds(for:.mediaBox); c.saveGState(); c.clip(to:CGRect(x:0,y:y,width:W,height:s.h)); c.setFillColor(CGColor(red:1,green:1,blue:1,alpha:1)); c.fill(CGRect(x:0,y:y,width:W,height:s.h))
 c.translateBy(x:-s.x0*Double(b.width)*s.sc,y:y-(1-s.y1)*Double(b.height)*s.sc); c.scaleBy(x:s.sc,y:s.sc); s.p.draw(with:.mediaBox,to:c); c.restoreGState(); y-=8 }
try! r.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:a[2]))
