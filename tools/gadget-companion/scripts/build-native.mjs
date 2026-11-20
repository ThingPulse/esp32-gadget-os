if(process.platform==='win32')await import('./build-windows-native.mjs');
else if(process.platform==='darwin')await import('./build-native-media.mjs');
else throw Error('Desktop builds currently support macOS and Windows.');
