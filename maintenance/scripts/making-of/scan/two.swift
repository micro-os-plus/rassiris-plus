import Foundation
import PDFKit
import AppKit
// two <pdf> <out.png> <scale> <page> <page>
let a = CommandLine.arguments
let doc = PDFDocument(url: URL(fileURLWithPath: a[1]))!
let s = CGFloat(Double(a[3])!)
let ps = a[4...].map { doc.page(at: Int($0)!)! }
let b = ps[0].bounds(for: .mediaBox)
let w = Int(b.width*s)*ps.count, h = Int(b.height*s)
let c = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0, space: CGColorSpaceCreateDeviceGray(), bitmapInfo: CGImageAlphaInfo.none.rawValue)!
c.setFillColor(gray: 1, alpha: 1); c.fill(CGRect(x: 0, y: 0, width: w, height: h))
for (i,p) in ps.enumerated() { c.saveGState(); c.translateBy(x: CGFloat(i)*CGFloat(Int(b.width*s)), y: 0); c.scaleBy(x: s, y: s); p.draw(with: .mediaBox, to: c); c.restoreGState() }
let rep = NSBitmapImageRep(cgImage: c.makeImage()!)
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: a[2]))
