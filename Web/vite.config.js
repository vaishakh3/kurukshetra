import { defineConfig } from 'vite';
export default defineConfig({
  base: './',
  server: { fs: { allow: ['..'] }, allowedHosts: true },
  preview: { allowedHosts: true },
  build: { target: 'es2022', chunkSizeWarningLimit: 2000 },
});
