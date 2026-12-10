# compone le foto delle due istanze come sullo schermo: finestre affiancate, Spettro sotto
import sys
from PIL import Image
d, W, H = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
out = Image.new('RGB', (W, H), (40, 44, 52))
for i, r in enumerate(sys.argv[4:6] if len(sys.argv) > 5 else ['laytest', 'laytest2']):
    x = i * W // 2
    m = Image.open(f'{d}/{r}.png').convert('RGB')
    out.paste(m.crop((0, 0, min(m.width, W // 2), m.height)), (x, 0))
    try:
        s = Image.open(f'{d}/{r}-spettro.png').convert('RGB')
        out.paste(s.crop((0, 0, min(s.width, W // 2), s.height)), (x, m.height + 2))
    except FileNotFoundError:
        pass
out.save(f'{d}/affiancate-{W}x{H}.png')
print(out.size)
