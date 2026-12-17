416aab

# VFD-driver

All credits for the real implementation go to @willfreyman, i just hacked together a C version (mostly with codex tbf)

micropython driver for those 6 digit 5x7 dot matrix vfd modules. bit bangs the serial so any 3 gpio pins work.

## supported modules

| manufacturer | model | digits |
|--------------|-------|--------|
| Futaba | 000FV959IN | 6 |
| BOE | CIG14-0604B | 6 |
| Futaba | 8-MD-06INKM | 8 |

6 digit is the default. for the 8 digit one do `VFD(digits=8)`

## wiring

| vfd | default pin |
|-----|-------------|
| CS  | 4 |
| DIN | 5 |
| CLK | 6 |

plus power and ground, check what voltage your module wants. mine uses 5v


different pins? just pass them in: `VFD(cs=10, din=11, clk=12)`

## install

copy `vfd.py` onto the board

## example

```python
from vfd import VFD
from time import sleep_ms

vfd = VFD()

vfd.text("HELLO")
sleep_ms(1000)

vfd.scroll("way too long for six digits", speed=300)

vfd.brightness(240) # max

# custom char, 5 bytes, one per column
vfd.defineChar(0, [0x7F, 0x41, 0x41, 0x41, 0x7F])
vfd.char(0, 0) # slot 0 in the leftmost spot

# pixels, 30x7 for 6 digits
for i in range(7):
    vfd.pixel(i, i, 1)
vfd.show()
```

## methods

- `text(text)` shows up to 6 chars, pads with spaces
- `scroll(text, speed=500)` scrolls text thats too long, speed is ms per step
- `char(position, char)` one char at one spot, 0 is leftmost. takes a string or a char code
- `brightness(value)` 0 to 240
- `displayOn()` / `displayOff()`
- `clear()`
- `defineChar(index, bitmap)` saves a custom char to slot 0-7, memory is volitile so u lose your saved chars on power loss
- `pixel(x, y, state)` sets a pixel in the framebuffer
- `show()` pushes the framebuffer to the display

## stuff that got me

- the display is addressed backwards, rightmost digit is 0x20 and leftmost is 0x25. `text()` and `char()` handle it so you dont have to
- custom chars are stored in ram, theyre gone when it loses power
- if you change a custom char slot, anything showing that slot updates right away, no need to call `char()` again
- `show()` uses custom slots 0-5 so it overwrites whatever you put there with `defineChar()`
- on the 8 digit one `show()` uses all 8 slots, so you cant use `defineChar()` and the framebuffer at the same time

## license

MIT, see LICENSE
