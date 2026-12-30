import PDFKit
import AppKit
let a=CommandLine.arguments
let d=PDFDocument(url:URL(fileURLWithPath:a[1]))!
if a[2]=="list" {
  print("pages",d.pageCount)
  for i in 0..<d.pageCount {
    let s=(d.page(at:i)!.string ?? "").split(separator:"\n").map{$0.trimmingCharacters(in:.whitespaces)}.filter{ !$0.isEmpty && !$0.contains("biblioteca-digitala")}
    print(i+1,"|",s.first?.prefix(45) ?? "-","|",s.last?.prefix(30) ?? "-")
  }
} else {
  let sc=CGFloat(Double(a[3])!)
  for p in a[4...] { let i=Int(p)!; let pg=d.page(at:i-1)!; let b=pg.bounds(for:.mediaBox)
    let w=Int(b.width*sc),h=Int(b.height*sc)
    let r=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:w,pixelsHigh:h,bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
    let g=NSGraphicsContext(bitmapImageRep:r)!; let c=g.cgContext
    c.setFillColor(CGColor(red:1,green:1,blue:1,alpha:1)); c.fill(CGRect(x:0,y:0,width:w,height:h)); c.scaleBy(x:sc,y:sc)
    pg.draw(with:.mediaBox,to:c)
    try! r.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:"\(a[2])/p\(i).png")) }
}
