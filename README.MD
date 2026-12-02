# DXVK-Malleus

DXVK 3.0.2 modificado para que funcione en GPUs **Mali-G52** (Bifrost, Vulkan 1.3) bajo Winlator.

DXVK original asume funciones de Vulkan que la G52 no tiene y por eso se rompe o directamente no arranca. Este fork reemplaza esas funciones por otros caminos que dan el mismo resultado visual, sin degradar.

**Estado:** compila para x64 y x86. Todavía no probado en Winlator.

## Qué cambia respecto a DXVK

La G52 no tiene descriptor heap/buffer, nullDescriptor, descriptor indexing, depthClamp, multiDrawIndirect, clip/cull distance, fillModeNonSolid ni compresión BC. Se reemplazan así:

- **Descriptor sets clásicos** en lugar de descriptor heap/buffer: samplers, blits, swapchain, HUD, mipgen y D3D9 de función fija.
- **nullDescriptor:** recursos dummy.
- **multiDrawIndirect:** bucle de draws.
- **Clip/cull distance:** convertidos a varyings. El clip se descarta por fragmento.
- **Geometry shader inyectado** para wireframe, depth clamp y cull distance exacto (semántica D3D: se descarta la primitiva si todos sus vértices tienen la misma distancia negativa).
- **BC1-BC7:** se decodifican por compute shader a RGBA8 (RGBA16F para BC6H) al subir la textura.

## Limitaciones conocidas

- Leer de vuelta texturas BC (readback/staging) no recupera el BC original.
- Copias entre BC y otro formato, y BC en texturas 3D o multisample: error en el log.
- El GS inyectado no reenvía Layer/ViewportIndex, PointSize ni transform feedback.
- Si el juego trae su propio GS o tessellation, el cull distance es por fragmento (aproximado).
- Topologías con adyacencia: sin GS inyectado.

## Compilar

Pensado para Termux, con cross-compilación a mingw. Requiere meson, ninja, glslang, zstd y los toolchains `x86_64-w64-mingw32` e `i686-w64-mingw32`.

    ./mkmaleus

Compila x64 y x86 y genera `dxvk-malleus-3.0.2.wcp` (tar + zstd).

## Instalar en Winlator

Pendiente: sin verificar el formato del `profile.json` del `.wcp` contra Winlator.

Para depurar, correr el juego con `DXVK_LOG_LEVEL=debug`.

## Licencia

Copyright (c) 2026 LexusYTG. GPL-3.0, ver `LICENSE.md`.

Licencia y README originales de DXVK en `old/`.
