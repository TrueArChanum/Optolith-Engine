
// game_bootstrap.js

async function loadAssetsPak(Module) {
    const pakURL = window.assetAPI.getAssetPath("Assets.pak");
    console.log("📦 Loading Assets.pak:", pakURL);

    const response = await fetch(pakURL);
    if (!response.ok) {
        console.error("❌ Failed to fetch Assets.pak");
        return;
    }

    const data = new Uint8Array(await response.arrayBuffer());
    Module.FS.writeFile("/Assets.pak", data);
    console.log("📦 Assets.pak loaded into FS");
}

export async function initGameBootstrap() {
    const canvas = document.getElementById("canvas");

    createGameModule({
        locateFile: path => "game/" + path,
        canvas: canvas,

        async onRuntimeInitialized() {
            console.log("🔥 WASM runtime initialized");
            window.Module = this;

            await loadAssetsPak(this);
            // No waitForGameReady – let the C side run as usual
        }
    }).then(Module => {
        console.log("✅ Emscripten module loaded");
        window.Module = Module;
        Module.canvas = canvas;
    });
}
