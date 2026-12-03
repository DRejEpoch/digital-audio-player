# Test assets

`test.mp3`: a 20 s synthetic clip (128 kbps CBR, 44.1 kHz stereo). Left channel is an
arpeggio, right channel a bass line, so a stereo channel swap is easy to hear.
Generated with:

```sh
ffmpeg -f lavfi -i "aevalsrc=exprs='0.35*sin(2*PI*t*220*pow(2,(floor(mod(t*4,8))*12/7)/12))*exp(-3*mod(t,0.25))|0.30*sin(2*PI*t*110*pow(2,floor(mod(t/2,4))*5/12))':s=44100:d=20" \
  -ac 2 -c:a libmp3lame -b:a 128k -metadata title="DAP test clip" test.mp3
```

`test16_44k.flac` / `test24_48k.flac`: the same signal, 8 s each, as FLAC at 16-bit/44.1 kHz and
24-bit/48 kHz. They test both bit depths and a sample-rate change between tracks.
Generated with (note the `${EXPR}` braces: in zsh, `$EXPR:s=...` is a substitution modifier):

```sh
EXPR="aevalsrc=exprs='<same expression as above>'"
ffmpeg -nostdin -f lavfi -i "${EXPR}:s=44100:d=8" -ac 2 -c:a flac -sample_fmt s16 test16_44k.flac
ffmpeg -nostdin -f lavfi -i "${EXPR}:s=48000:d=8" -ac 2 -c:a flac -sample_fmt s32 -bits_per_raw_sample 24 test24_48k.flac
```
