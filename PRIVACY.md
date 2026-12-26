# Privacy

Hero's Tail Recompiled collects nothing. It goes online only when you ask for the
[remaster of the textures](docs/launcher/remaster.md): "Download and test" fetches an upscaler and a model from GitHub and
Hugging Face with `curl`. They see your address and which file it is, as with every download. Your textures stay on your
computer.

Building it downloads four libraries from GitHub the first time: SDL3, glslang, SPIRV-Cross and Capstone.

What the game saves, your settings, the shaders it needed and textures you let it
write out go to one folder on your computer ([where](docs/development/running.md)). When you report a problem,
you choose what to attach; a log contains the folder paths you started the
program with.

The launcher opens a page of this project on GitHub in your browser when you ask it to. For a version of the disc it does
not know, that page is a new report with the day the game was built, its region, its version and its hash filled in.
Nothing is sent before you send it there.

This page changes together with every feature that goes online.
