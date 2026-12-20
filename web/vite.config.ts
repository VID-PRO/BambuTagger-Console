import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

// Relative base so the built bundle can be embedded into the firmware and
// served from the device root (or from any sub path in a hosted preview).
export default defineConfig({
  plugins: [react()],
  base: './',
  build: {
    outDir: 'dist',
    emptyOutDir: true,
    target: 'es2020',
    cssCodeSplit: false,
    assetsInlineLimit: 0,
    rollupOptions: {
      output: {
        // Content-hashed file names: the embedded index.html is served with
        // no-cache, so after a firmware update the browser fetches the new
        // bundle immediately instead of reusing a cached app.js for an hour.
        entryFileNames: 'assets/app.[hash].js',
        chunkFileNames: 'assets/[name].[hash].js',
        assetFileNames: 'assets/[name].[hash][extname]',
      },
    },
  },
  server: {
    host: '127.0.0.1',
    port: 5173,
  },
});
