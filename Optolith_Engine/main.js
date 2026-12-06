
// main.js

// Silence Electron security warnings in dev.
process.env.ELECTRON_DISABLE_SECURITY_WARNINGS = 'true';

const { app, BrowserWindow, screen, session, ipcMain } = require('electron');
const path = require('path');
const net = require('net');

let tcpSocket = null;        // client socket (when joining)
let tcpServer = null;        // server listener (when hosting)
let tcpClientSocket = null;  // accepted client socket (when hosting)

// Enable required Chromium features before app ready.
app.commandLine.appendSwitch('enable-features', 'AudioWorklet,SharedArrayBuffer');

// Cross-origin isolation / CSP
function setCrossOriginIsolationHeaders(sess) {
    sess.webRequest.onHeadersReceived((details, callback) => {
        const responseHeaders = details.responseHeaders || {};

        responseHeaders['Cross-Origin-Opener-Policy'] = ['same-origin'];
        responseHeaders['Cross-Origin-Embedder-Policy'] = ['require-corp'];

        const csp = [
            "default-src 'self';",
            "script-src 'self' 'unsafe-inline' 'unsafe-eval';",
            "style-src 'self' 'unsafe-inline';",
            "img-src 'self' data: file: blob:;",
            "font-src 'self' data: file:;",
            "media-src 'self' data: file: blob:;",
            "connect-src 'self' data: blob:;",
            "worker-src 'self' blob:;",
            "frame-src 'self';"
        ].join(' ');

        responseHeaders['Content-Security-Policy'] = [csp];

        callback({ responseHeaders });
    });
}

// Window creation
function createWindow() {
    const { width, height } = screen.getPrimaryDisplay().workAreaSize;

    const isDev = !app.isPackaged;
    const preloadPath = isDev
    ? path.join(__dirname, 'preload.js')
    : path.join(process.resourcesPath, 'preload.js');

    const win = new BrowserWindow({
        width,
        height,
        fullscreen: true,
        autoHideMenuBar: true,
        webPreferences: {
            contextIsolation: true,
            devTools: true,
            sandbox: false,
            preload: preloadPath,
            nodeIntegration: false,
            webSecurity: true,
            enableBlinkFeatures: 'SharedArrayBuffer',
            experimentalFeatures: true
        }
    });

    win.webContents.setAudioMuted(false);

    win.webContents.on('did-finish-load', async () => {
        try {
            await win.webContents.executeJavaScript(`
            console.log('crossOriginIsolated:', window.crossOriginIsolated);
            console.log('AudioWorkletNode available:', typeof AudioWorkletNode !== 'undefined');
            `);
        } catch {
            // ignore
        }
    });

    win.loadFile('index.html');
}

app.whenReady().then(() => {
    setCrossOriginIsolationHeaders(session.defaultSession);
    createWindow();
});

app.on('window-all-closed', () => {
    if (process.platform !== 'darwin') app.quit();
});

app.on('activate', () => {
    if (BrowserWindow.getAllWindows().length === 0) {
        setCrossOriginIsolationHeaders(session.defaultSession);
        createWindow();
    }
});

// TCP networking (Node net <-> renderer IPC)
// Client connect (join game)
ipcMain.on('tcp-connect', (event, host, port) => {
    const sender = event.sender;

    if (tcpSocket) {
        tcpSocket.destroy();
        tcpSocket = null;
    }

    tcpSocket = net.createConnection({ host, port }, () => {
        sender.send('tcp-connected');
    });

    tcpSocket.on('data', (data) => {
        sender.send('tcp-data', data);
    });

    tcpSocket.on('close', () => {
        sender.send('tcp-closed');
        tcpSocket = null;
    });

    tcpSocket.on('error', (err) => {
        console.error('TCP client error:', err);
        sender.send('tcp-error', err.message);
    });
});

// Host listen (host game)
ipcMain.on('tcp-listen', (event, port) => {
    const sender = event.sender;

    if (tcpServer) {
        tcpServer.close();
        tcpServer = null;
    }
    if (tcpClientSocket) {
        tcpClientSocket.destroy();
        tcpClientSocket = null;
    }

    tcpServer = net.createServer((socket) => {
        tcpClientSocket = socket;
        sender.send('tcp-client-connected');

        socket.on('data', (data) => {
            sender.send('tcp-data', data);
        });

        socket.on('close', () => {
            sender.send('tcp-closed');
            tcpClientSocket = null;
        });

        socket.on('error', (err) => {
            console.error('TCP server client error:', err);
            sender.send('tcp-error', err.message);
        });
    });

    tcpServer.on('error', (err) => {
        console.error('TCP server error:', err);
        sender.send('tcp-error', err.message);
    });

    tcpServer.listen(port, () => {
        sender.send('tcp-listening');
    });
});

// Send data (both client and host)
ipcMain.on('tcp-send', (_event, data) => {
    if (tcpSocket && tcpSocket.writable) {
        tcpSocket.write(Buffer.from(data));
    } else if (tcpClientSocket && tcpClientSocket.writable) {
        tcpClientSocket.write(Buffer.from(data));
    }
});

// Close everything
ipcMain.on('tcp-close', (event) => {
    const sender = event.sender;

    if (tcpSocket) {
        tcpSocket.end();
        tcpSocket = null;
    }
    if (tcpClientSocket) {
        tcpClientSocket.end();
        tcpClientSocket = null;
    }
    if (tcpServer) {
        tcpServer.close();
        tcpServer = null;
    }

    sender.send('tcp-closed');
});
