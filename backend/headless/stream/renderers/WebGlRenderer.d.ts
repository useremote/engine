export class WebGlRenderer {
  static create(canvas: HTMLCanvasElement, options: { algo: string; videoCodec: string; desynchronized: boolean; yuv444: boolean }): Promise<WebGlRenderer>;
  setOutputSize(width: number, height: number): void;
  setAlgo(algorithm: string): boolean;
  setMwsrOverrides(overrides: Record<string, number> | null): void;
  draw(frame: VideoFrame): Promise<void>;
  dispose(): void;
}
