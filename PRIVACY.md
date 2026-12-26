# Privacy

Hero's Tail Recompiled collects nothing and does not go online. Building it
downloads four libraries from GitHub the first time: SDL3, glslang, SPIRV-Cross
and Capstone.

What the game saves, your settings, the shaders it needed and textures you let it
write out go to one folder on your computer ([where](docs/development/running.md)). When you report a problem,
you choose what to attach; a log contains the folder paths you started the
program with.

The launcher opens a page of this project on GitHub in your browser when you ask it to. For a version of the disc it does
not know, that page is a new report with the day the game was built, its region, its version and its hash filled in.
Nothing is sent before you send it there.

This page changes together with the first feature that goes online.
