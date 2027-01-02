from PIL import Image, ImageFont, ImageDraw
font=ImageFont.truetype("DejaVuSans-Bold.ttf",44)
im=Image.new("L",(768,288))
d=ImageDraw.Draw(im)
advance=[]
for n in range(96):
    ch=chr(n+32)
    d.text((n%16*48,n//16*48-3),ch,255,font=font)
    advance.append(round(font.getlength(ch)))
im.putpixel((767,287),255)
with open("font.inc","w") as out:
    print("unsigned char atlas[]={",",".join(map(str,im.tobytes())),"};",file=out)
    print("int advance[]={",",".join(map(str,advance)),"};",file=out)
