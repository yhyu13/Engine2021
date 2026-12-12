#Long March Engine Project (Engine2021)

C++ 20 <br/>
OpenGL 4.5 <br/>
VS2019 16.8 <br/>
Win10 x64 <br/>
Linux x64 (premake5/gmake2; see DOC/linux/PORTING.md) <br/>

##Current status (2026-12-12)

- 100/100 catalog features implemented: 98 fully done, 2 partial.
  See `DOC/features/STATUS.md` and `DOC/features/BLOCKERS.md`.
- Linux + OpenGL is the verified runtime; release builds are byte-reproducible.
- Agent surface: 99 tools over JSON-RPC/MCP, with 49 scenarios, replay,
  time travel, physics determinism, asset DB and CI matrix.
- Blocked partials: separate-world session isolation, Vulkan/Windows matrix
  rows (no Vulkan shader backend, no Windows toolchain here).

##Startup (Linux)

```bash
./scripts/build-linux.sh debug
cd samples/demo && ./run-linux.sh
```

##Startup (Windows)

The project contains source of the engine, and source sample applications.

1. Use `git lfs pull` to download zipped large files.

2. Run `./unzip-assets.bat` in the root folder to unzip large files.

3. In each sample project, run `generate-project.bat` script to generate a MSCV solution for the application.

4. To create your own application, please follow the same folder structure(or change path settings in application/engine-config.json for each project). 

Optional: <br/>
Run index.html under engine/external/Remotery/vis/ for profiling. Beware that it may block other profiling tools such as Nvidia Nsight. 


###Sample screenshots

SSR
![demo_ssr](./samples/screenshots/demo_ssr.jpg)

SSDO
![demo_ssdo](./samples/screenshots/demo_ssdo.jpg)

![demo_ssdo_2](./samples/screenshots/demo_ssdo_2.jpg)

Motion Blur
![demo_motionblur](./samples/screenshots/demo_motionblur.png)

Editor
![demo_editor](./samples/screenshots/demo_editor.png)

Asteriod
![Asteriod_editor](./samples/screenshots/Asteriod_editor.png)

![Asteriod_gameplay](./samples/screenshots/Asteriod_gameplay.jpg)

##Special Thanks
Team G.S.W.Y @ DigiPen GAM541Fa19 and Team 4a games @ DigiPen GAM550Sp20 <br/>
Dushyant Shukla <br/>
Jie-Yang Tan <br/>
Kyle Wang <br/>
Taksh Goyal <br/>




