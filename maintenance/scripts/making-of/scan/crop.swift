import Foundation
import PDFKit
import AppKit
// r <pdf> <out.png> <scale> <page> [x y w h  (fractions, from the top)]
let a = CommandLine.arguments
let doc = PDFDocument(url: URL(fileURLWithPath: a[1]))!
let scale = CGFloat(Double(a[3])!)
let page = doc.page(at: Int(a[4])!)!
let b = page.bounds(for: .mediaBox)
var r = CGRect(x: 0, y: 0, width: 1, height: 1)
if a.count > 8 { r = CGRect(x: Double(a[5])!, y: Double(a[6])!, width: Double(a[7])!, height: Double(a[8])!) }
let w = Int(b.width*scale*r.width), h = Int(b.height*scale*r.height)
let c = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0, space: CGColorSpaceCreateDeviceGray(), bitmapInfo: CGImageAlphaInfo.none.rawValue)!
c.setFillColor(gray: 1, alpha: 1); c.fill(CGRect(x: 0, y: 0, width: w, height: h))
c.translateBy(x: -b.width*scale*r.minX, y: -b.height*scale*(1-r.minY-r.height))
c.scaleBy(x: scale, y: scale)
page.draw(with: .mediaBox, to: c)
let rep = NSBitmapImageRep(cgImage: c.makeImage()!)
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: a[2]))
