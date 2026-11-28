import Cocoa
import CoreText
let output=CommandLine.arguments[1]
try FileManager.default.createDirectory(atPath:output,withIntermediateDirectories:true)
let fontURL=URL(fileURLWithPath:"/Library/Fonts/EurostileLTPro-BoldEx2.otf")
CTFontManagerRegisterFontsForURL(fontURL as CFURL,.process,nil)
let fontName="EurostileLTPro-BoldEx2"
let size=1024
let color=CGColor(gray:0,alpha:1)
let context=CGContext(data:nil,width:size,height:size,bitsPerComponent:8,bytesPerRow:size*4,space:CGColorSpaceCreateDeviceRGB(),bitmapInfo:CGImageAlphaInfo.premultipliedLast.rawValue)!
context.setFillColor(CGColor(gray:1,alpha:1));context.fill(CGRect(x:0,y:0,width:size,height:size));context.setFillColor(color)
var svgPaths:[String]=[]
func pathData(_ path:CGPath)->String {
 var s=""
 func p(_ v:CGPoint)->String {String(format:"%.3f %.3f",v.x,v.y)}
 path.applyWithBlock { ptr in
  let e=ptr.pointee
  switch e.type {
  case .moveToPoint:s+="M"+p(e.points[0])
  case .addLineToPoint:s+="L"+p(e.points[0])
  case .addQuadCurveToPoint:s+="Q"+p(e.points[0])+" "+p(e.points[1])
  case .addCurveToPoint:s+="C"+p(e.points[0])+" "+p(e.points[1])+" "+p(e.points[2])
  case .closeSubpath:s+="Z"
  @unknown default:break
  }
 }
 return s
}
func paint(_ path:CGPath){context.addPath(path);context.fillPath();svgPaths.append("<path d=\"\(pathData(path))\"/>")}
for (r,width):(CGFloat,CGFloat) in [(455,5),(442,2.5)] {
 let p=CGPath(ellipseIn:CGRect(x:512-r,y:512-r,width:2*r,height:2*r),transform:nil)
 context.setStrokeColor(color);context.setLineWidth(width);context.addPath(p);context.strokePath()
 svgPaths.append("<circle cx=\"512\" cy=\"512\" r=\"\(r)\" fill=\"none\" stroke=\"black\" stroke-width=\"\(width)\"/>")
}
func glyphs(_ text:String,_ font:CTFont)->([CGGlyph],[CGSize]) {
 let chars=Array(text.utf16);var gs=[CGGlyph](repeating:0,count:chars.count)
 precondition(CTFontGetGlyphsForCharacters(font,chars,&gs,chars.count))
 var advances=[CGSize](repeating:.zero,count:gs.count);CTFontGetAdvancesForGlyphs(font,.horizontal,gs,&advances,gs.count)
 return(gs,advances)
}
func curved(_ text:String,radius:CGFloat,span:CGFloat,top:Bool){
 let reference=CTFontCreateWithName(fontName as CFString,100,nil)
 let (_,referenceWidths)=glyphs(text,reference);let tracking:CGFloat=6.5
 let wanted=radius*span
 let fs=(wanted-tracking*CGFloat(text.count-1))/referenceWidths.reduce(CGFloat(0),{$0+$1.width})*100
 let font=CTFontCreateWithName(fontName as CFString,fs,nil)
 precondition((CTFontCopyPostScriptName(font) as String)==fontName,"Exact Eurostile Bold Extended font is required")
 let(gs,widths)=glyphs(text,font)
 let total=widths.reduce(CGFloat(0),{$0+$1.width})+tracking*CGFloat(gs.count-1)
 var cursor:CGFloat = -total/2
 for (i,g) in gs.enumerated(){
  let width=widths[i].width
  let theta:CGFloat = top ? .pi/2-(cursor+width/2)/radius : 3 * .pi/2+(cursor+width/2)/radius
  let rotation:CGFloat = top ? theta - .pi/2 : theta + .pi/2
  var transform=CGAffineTransform(translationX:512+radius*cos(theta),y:512+radius*sin(theta)).rotated(by:rotation).translatedBy(x:-width/2,y:0)
  if let p=CTFontCreatePathForGlyph(font,g,nil)?.copy(using:&transform){paint(p)}
  cursor+=width+tracking
 }
}
curved("BOLTSHAUSER",radius:345,span:2.62,top:true)
curved("ARCHITEKTEN",radius:415,span:2.42,top:false)
for x:CGFloat in [139,885]{paint(CGPath(ellipseIn:CGRect(x:x-7,y:505,width:14,height:14),transform:nil))}
let centreFont=CTFontCreateWithName(fontName as CFString,265,nil)
let(gs,widths)=glyphs("AI",centreFont);let width=widths.reduce(CGFloat(0),{$0+$1.width})
let capHeight=CTFontGetCapHeight(centreFont)
var cursor:CGFloat=512-width/2
for(i,g) in gs.enumerated(){var t=CGAffineTransform(translationX:cursor,y:512-capHeight/2);if let p=CTFontCreatePathForGlyph(centreFont,g,nil)?.copy(using:&t){paint(p)};cursor+=widths[i].width}
let image=context.makeImage()!;let rep=NSBitmapImageRep(cgImage:image)
try rep.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:output+"/OfficeMCP-1024.png"))
let svg="<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 1024 1024\"><rect width=\"1024\" height=\"1024\" fill=\"white\"/><g transform=\"translate(0 1024) scale(1 -1)\" fill=\"black\">"+svgPaths.joined()+"</g></svg>"
try svg.write(toFile:output+"/OfficeMCP.svg",atomically:true,encoding:.utf8)
print("Created outlined Eurostile Bold Extended icon.")
