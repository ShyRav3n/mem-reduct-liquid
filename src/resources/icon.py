from PIL import Image,ImageDraw
s=1024
im=Image.new("RGBA",(s,s))
d=ImageDraw.Draw(im)
for i in range(512):
 t=i/512
 d.rounded_rectangle((i,i,1023-i,1023-i),max(0,255-i),fill=(int(5+100*(1-t)**20),int(86+139*(1-t)**5),255,255))
d.rounded_rectangle((96,40,928,582),214,fill=(32,149,255))
d.rounded_rectangle((246,246,778,778),105,outline="white",width=72)
for a in (360,512,664):
 for b,c in [(147,256),(768,877)]:
  d.rounded_rectangle((a-30,b,a+30,c),25,fill="white")
  d.rounded_rectangle((b,a-30,c,a+30),25,fill="white")
d.rounded_rectangle((400,400,624,624),62,fill="white")
im.save("liquid.ico",sizes=[(x,x) for x in (16,20,24,32,40,48,64,128,256)])
