import PDFKit
import AppKit
let a=CommandLine.arguments
let d=PDFDocument(url:URL(fileURLWithPath:a[1]))!; let sc:CGFloat=2.3
let ps=a[3...].map{Int($0)!}; let b=d.page(at:ps[0]-1)!.bounds(for:.mediaBox)
let w=Int(b.width*sc),h=Int(b.height*sc)
let r=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:w*ps.count,pixelsHigh:h,bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
let c=NSGraphicsContext(bitmapImageRep:r)!.cgContext
c.setFillColor(CGColor(red:1,green:1,blue:1,alpha:1)); c.fill(CGRect(x:0,y:0,width:w*ps.count,height:h))
for (k,p) in ps.enumerated() { c.saveGState(); c.translateBy(x:CGFloat(k*w),y:0); c.scaleBy(x:sc,y:sc); d.page(at:p-1)!.draw(with:.mediaBox,to:c); c.restoreGState() }
try! r.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:a[2]))
