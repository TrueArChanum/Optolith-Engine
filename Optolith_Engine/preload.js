
// preload.js

const { contextBridge } = require('electron');
const path = require('path');
const { pathToFileURL } = require('url');

const isDev = process.env.NODE_ENV === 'development' || process.defaultApp;

contextBridge.exposeInMainWorld('assetAPI', {
    getAssetPath: (filename) => {
        // DEV: Assets.pak lives in the project root (process.cwd())
        // PROD: Assets.pak is bundled into process.resourcesPath via extraResources
        const baseDir = isDev ? process.cwd() : process.resourcesPath;

        const resolvedPath = path.join(baseDir, filename);
        return pathToFileURL(resolvedPath).href;
    }
});
