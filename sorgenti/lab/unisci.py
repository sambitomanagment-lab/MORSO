from PIL import Image
m=Image.open('/tmp/f_m.png');d=Image.open('/tmp/f_d.png');print(m.size,d.size)
h=m.height;o=Image.new('RGB',(390*4+30,2350),'red')
for i in range(4):o.paste(m.crop((0,i*2350,390,min(h,(i+1)*2350))) if i*2350<h else Image.new('RGB',(1,1)),(i*400,0))
o.save('/tmp/fm.png');d.resize((720,d.height//2)).save('/tmp/fd.png')
a=Image.new('RGB',(1840,860));a.paste(Image.open('/tmp/h_m.png'),(0,0));a.paste(Image.open('/tmp/h_d.png'),(400,0));a.save('/tmp/hh.png')
