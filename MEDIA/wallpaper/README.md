# Wallpaper

Run `wallpaper /dd/FILES/photo.jpg` or pass a PNG path to apply an image.
Use `wallpaper --window /w2 /dd/FILES/photo.jpg` for a text pane.
Run `wallpaper --clear` or `wallpaper --window /w2 --clear` to restore the solid desktop. Put the same image
command in `/dd/startup` to apply it at boot.

The command sends RGB pixels to WINMAN. It accepts PNG and JPEG files of up
to 16 million pixels, with neither side above 8192 pixels, and fits larger
images into a 1920×1080 rectangle before sending them. It uses the embedded
MIT license option in [stb_image.h](vendor/stb_image.h), from
[stb revision 21866938](https://github.com/nothings/stb/tree/21866938dc8288aec83f31bb02e655a0d3847cd7).
