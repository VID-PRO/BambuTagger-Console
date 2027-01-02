import { useEffect, useState } from 'react';
import wordmarkUrl from '../assets/bambutagger-klein.png';
import { useViewBuddy } from '../lib/store';
import type { ConfigResponse, PrinterLive, StatusResponse } from '../lib/types';

const BG = '#1A1A1A';
const BAR = '#2D2D2D';
const BORDER = '#3D3D3D';
const TEXT = '#F5F5F5';
const MUTED = '#A0A0A0';
const DIM = '#808080';
const ACCENT = '#00C64D';
const ACCENT_DARK = '#00AE42';
const AMBER = '#E0A030';
const RED = '#F44336';
const RED_SOFT = '#FF8888';
const RED_BG = '#3A1A1A';
const FONT = 'Poppins, Montserrat, "Segoe UI", sans-serif';

function stateColor(state: string): string {
  switch ((state || 'IDLE').toUpperCase()) {
    case 'RUNNING':
    case 'PREPARE':
    case 'FINISH':
      return ACCENT;
    case 'PAUSE':
      return AMBER;
    case 'FAILED':
      return RED;
    default:
      return MUTED;
  }
}

function stateLabel(state: string): string {
  switch ((state || 'IDLE').toUpperCase()) {
    case 'RUNNING':
    case 'PREPARE':
      return 'Printing';
    case 'PAUSE':
      return 'Paused';
    case 'FAILED':
      return 'Failed';
    case 'FINISH':
      return 'Finished';
    default:
      return 'Idle';
  }
}

function isHighlight(state: string): boolean {
  const s = (state || 'IDLE').toUpperCase();
  return s === 'RUNNING' || s === 'PREPARE' || s === 'PAUSE' || s === 'FAILED';
}

function clip(text: string, max: number): string {
  const t = text || '';
  return t.length > max ? `${t.slice(0, Math.max(1, max - 1))}…` : t;
}

function trimNum(n: number): string {
  return String(Math.round(Number(n) || 0));
}

function remainingText(min: number, compact: boolean): string {
  const total = Math.max(0, Math.round(Number(min) || 0));
  const h = Math.floor(total / 60);
  const m = total % 60;
  if (compact) return h > 0 ? `${h}h${String(m).padStart(2, '0')}` : `${m}m`;
  return h > 0 ? `${h}h ${String(m).padStart(2, '0')}m` : `${m}m`;
}

function ThumbPlaceholder({ cx, cy, size }: { cx: number; cy: number; size: number }) {
  const k = size / 24;
  return (
    <g transform={`translate(${cx},${cy}) scale(${k})`}>
      <rect x={-9} y={-9} width={18} height={18} rx={2} fill="none" stroke={DIM} strokeWidth={2} />
      <circle cx={-4} cy={-4} r={1.5} fill={DIM} />
      <path d="M-9 5l5-5 3 3 4-4 6 6" fill="none" stroke={DIM} strokeWidth={2} strokeLinejoin="round" />
    </g>
  );
}

/** Mirrors the display logic: alternate job thumbnail and camera every 5 s while printing. */
function usePrinterMedia(p: PrinterLive | undefined) {
  const k = useViewBuddy();
  const state = (p?.state || 'IDLE').toUpperCase();
  const printLike = state === 'RUNNING' || state === 'PAUSE' || state === 'FINISH';
  const hasThumb = Boolean(p?.has_thumb);
  const hasCamera = Boolean(p?.has_camera);
  const canAlt = printLike && hasCamera && hasThumb;
  const [camPhase, setCamPhase] = useState(false);
  const [imgError, setImgError] = useState(false);

  useEffect(() => {
    setCamPhase(false);
  }, [p?.idx, p?.job_name, p?.plate_num]);

  useEffect(() => {
    setCamPhase(false);
    if (!canAlt) return;
    const timer = window.setInterval(() => setCamPhase((v) => !v), 5000);
    return () => window.clearInterval(timer);
  }, [canAlt, p?.idx]);

  useEffect(() => {
    setImgError(false);
  }, [p?.thumb_gen, p?.camera_gen, camPhase]);

  const showCamera = printLike && hasCamera && !imgError && (camPhase || !hasThumb);
  const thumbSrc = p && hasThumb ? k.thumbUrl(p.idx, p.thumb_gen) : '';
  const cameraSrc = p && hasCamera ? k.cameraUrl(p.idx, p.camera_gen) : '';
  const imgSrc = imgError ? '' : showCamera ? cameraSrc : thumbSrc;
  return { imgSrc, onError: () => setImgError(true) };
}

function InfoRow({
  x,
  y,
  width,
  caption,
  value,
  captionW,
  valueSize,
}: {
  x: number;
  y: number;
  width: number;
  caption: string;
  value: string;
  captionW: number;
  valueSize: number;
}) {
  return (
    <>
      <text x={x} y={y + 10} fill={MUTED} fontSize={12} fontFamily={FONT}>
        {caption}
      </text>
      <text
        x={x + width}
        y={y + 11}
        fill={TEXT}
        fontSize={valueSize}
        fontFamily={FONT}
        textAnchor="end"
      >
        {clip(value, Math.max(4, Math.floor((width - captionW) / (valueSize * 0.58))))}
      </text>
    </>
  );
}

function PrinterCard({
  p,
  x,
  y,
  w,
  h,
  compact,
}: {
  p: PrinterLive;
  x: number;
  y: number;
  w: number;
  h: number;
  compact: boolean;
}) {
  const state = (p.state || 'IDLE').toUpperCase();
  const color = stateColor(state);
  const highlight = isHighlight(state);
  const { imgSrc, onError } = usePrinterMedia(p);
  const name = p.name || `Printer ${p.idx + 1}`;
  const job = p.job_name || '';
  const progress = Math.max(0, Math.min(100, Math.round(Number(p.progress) || 0)));
  const nozzle =
    p.temp_nozzle_t > 0.5
      ? compact
        ? `${trimNum(p.temp_nozzle)}/${trimNum(p.temp_nozzle_t)}°`
        : `${trimNum(p.temp_nozzle)}°C / ${trimNum(p.temp_nozzle_t)}°C`
      : compact
        ? `${trimNum(p.temp_nozzle)}°`
        : `${trimNum(p.temp_nozzle)}°C`;
  const bed =
    p.temp_bed_t > 0.5
      ? compact
        ? `${trimNum(p.temp_bed)}/${trimNum(p.temp_bed_t)}°`
        : `${trimNum(p.temp_bed)}°C / ${trimNum(p.temp_bed_t)}°C`
      : compact
        ? `${trimNum(p.temp_bed)}°`
        : `${trimNum(p.temp_bed)}°C`;
  const chamber = compact ? `${trimNum(p.temp_chamber)}°` : `${trimNum(p.temp_chamber)}°C`;
  const layers = compact ? `${p.layer_cur}/${p.layer_total}` : `${p.layer_cur} / ${p.layer_total}`;
  const remain = remainingText(p.remaining_min, compact);
  const speed = `${trimNum(p.speed_pct)}%`;

  return (
    <g>
      <rect
        x={x}
        y={y}
        width={w}
        height={h}
        rx={6}
        fill={BAR}
        stroke={highlight ? color : BORDER}
        strokeWidth={1}
      />
      <circle cx={x + 15} cy={y + (compact ? 18 : 22)} r={5} fill={color} />
      <text
        x={x + 26}
        y={y + (compact ? 21 : 25)}
        fill={TEXT}
        fontSize={compact ? 16 : 20}
        fontWeight={600}
        fontFamily={FONT}
      >
        {clip(name, compact ? 25 : 42)}
      </text>
      <text
        x={x + w - 10}
        y={y + (compact ? 20 : 25)}
        fill={color}
        fontSize={compact ? 12 : 14}
        fontFamily={FONT}
        textAnchor="end"
      >
        {stateLabel(state)}
      </text>
      <text
        x={x + 10}
        y={y + (compact ? 39 : 51)}
        fill={job ? ACCENT : MUTED}
        fontSize={compact ? 12 : 14}
        fontFamily={FONT}
      >
        {clip(job || 'No active print', compact ? 50 : 80)}
      </text>

      {compact ? (
        <>
          <defs>
            <clipPath id={`vb-thumb-${p.idx}`}>
              <rect x={x + 10} y={y + 46} width={64} height={64} rx={6} />
            </clipPath>
          </defs>
          <rect x={x + 10} y={y + 46} width={64} height={64} rx={6} fill={BG} stroke={BORDER} strokeWidth={1} />
          {imgSrc ? (
            <image
              href={imgSrc}
              x={x + 10}
              y={y + 46}
              width={64}
              height={64}
              preserveAspectRatio="xMidYMid slice"
              clipPath={`url(#vb-thumb-${p.idx})`}
              onError={onError}
            />
          ) : (
            <ThumbPlaceholder cx={x + 42} cy={y + 78} size={27} />
          )}
          <InfoRow x={x + 82} y={y + 46} width={(w - 92 - 10) / 2} caption="Nozzle" value={nozzle} captionW={52} valueSize={14} />
          <InfoRow x={x + 82} y={y + 66} width={(w - 92 - 10) / 2} caption="Bed" value={bed} captionW={52} valueSize={14} />
          <InfoRow x={x + 82} y={y + 86} width={(w - 92 - 10) / 2} caption="Chamber" value={chamber} captionW={52} valueSize={14} />
          <InfoRow x={x + 82 + (w - 92 + 10) / 2} y={y + 46} width={(w - 92 - 10) / 2} caption="Layers" value={layers} captionW={52} valueSize={14} />
          <InfoRow x={x + 82 + (w - 92 + 10) / 2} y={y + 66} width={(w - 92 - 10) / 2} caption="Speed" value={speed} captionW={52} valueSize={14} />
          <InfoRow x={x + 82 + (w - 92 + 10) / 2} y={y + 86} width={(w - 92 - 10) / 2} caption="Left" value={remain} captionW={52} valueSize={14} />
          <rect x={x + 10} y={y + h - 20} width={w - 72} height={8} rx={4} fill={BORDER} />
          {progress > 0 ? (
            <rect x={x + 10} y={y + h - 20} width={((w - 72) * progress) / 100} height={8} rx={4} fill={color} />
          ) : null}
          <text
            x={x + w - 10}
            y={y + h - 8}
            fill={state === 'IDLE' ? MUTED : color}
            fontSize={14}
            fontFamily={FONT}
            textAnchor="end"
          >
            {progress}%
          </text>
        </>
      ) : (
        <>
          {(() => {
            const barTop = h - 20;
            const bodyTop = 50;
            const bodyH = barTop - bodyTop;
            const thumbSize = 136;
            const thumbY = Math.max(bodyTop, bodyTop + Math.floor((bodyH - thumbSize) / 2));
            const infoX = 12 + thumbSize + 14;
            const infoW = w - infoX - 12;
            return (
              <>
                <defs>
                  <clipPath id={`vb-thumb-${p.idx}`}>
                    <rect x={x + 12} y={y + thumbY} width={thumbSize} height={thumbSize} rx={6} />
                  </clipPath>
                </defs>
                <rect x={x + 12} y={y + thumbY} width={thumbSize} height={thumbSize} rx={6} fill={BG} stroke={BORDER} strokeWidth={1} />
                {imgSrc ? (
                  <image
                    href={imgSrc}
                    x={x + 12}
                    y={y + thumbY}
                    width={thumbSize}
                    height={thumbSize}
                    preserveAspectRatio="xMidYMid slice"
                    clipPath={`url(#vb-thumb-${p.idx})`}
                    onError={onError}
                  />
                ) : (
                  <ThumbPlaceholder cx={x + 12 + thumbSize / 2} cy={y + thumbY + thumbSize / 2} size={44} />
                )}
                <InfoRow x={x + infoX} y={y + bodyTop + 2} width={infoW} caption="Nozzle" value={nozzle} captionW={62} valueSize={14} />
                <InfoRow x={x + infoX} y={y + bodyTop + 25} width={infoW} caption="Bed" value={bed} captionW={62} valueSize={14} />
                <InfoRow x={x + infoX} y={y + bodyTop + 48} width={infoW} caption="Chamber" value={chamber} captionW={62} valueSize={14} />
                <InfoRow x={x + infoX} y={y + bodyTop + 71} width={infoW} caption="Layers" value={layers} captionW={62} valueSize={14} />
                <InfoRow x={x + infoX} y={y + bodyTop + 94} width={infoW} caption="Remaining" value={remain} captionW={62} valueSize={14} />
                <InfoRow x={x + infoX} y={y + bodyTop + 117} width={infoW} caption="Speed" value={speed} captionW={62} valueSize={14} />
                <rect x={x + 12} y={y + barTop} width={w - 78} height={8} rx={4} fill={BORDER} />
                {progress > 0 ? (
                  <rect x={x + 12} y={y + barTop} width={((w - 78) * progress) / 100} height={8} rx={4} fill={color} />
                ) : null}
                <text
                  x={x + w - 12}
                  y={y + barTop + 12}
                  fill={state === 'IDLE' ? MUTED : color}
                  fontSize={16}
                  fontFamily={FONT}
                  textAnchor="end"
                >
                  {progress}%
                </text>
              </>
            );
          })()}
        </>
      )}
    </g>
  );
}

function WifiIcon({ x, y, color, size = 28 }: { x: number; y: number; color: string; size?: number }) {
  return (
    <svg x={x} y={y} width={size} height={size} viewBox="0 0 24 24" fill="none" stroke={color} strokeWidth={2.3} strokeLinecap="round">
      <path d="M2.5 8.5a15 15 0 0 1 19 0" />
      <path d="M5.5 12a10.5 10.5 0 0 1 13 0" />
      <path d="M8.5 15.5a6 6 0 0 1 7 0" />
      <circle cx="12" cy="19" r="1.2" fill={color} stroke="none" />
    </svg>
  );
}

function GearIcon({ cx, cy, color }: { cx: number; cy: number; color: string }) {
  const spokes = Array.from({ length: 8 }, (_, i) => {
    const a = (i * Math.PI) / 4;
    return {
      x1: cx + Math.cos(a) * 6.5,
      y1: cy + Math.sin(a) * 6.5,
      x2: cx + Math.cos(a) * 10,
      y2: cy + Math.sin(a) * 10,
    };
  });
  return (
    <g>
      <circle cx={cx} cy={cy} r={6.5} fill="none" stroke={color} strokeWidth={3} />
      <circle cx={cx} cy={cy} r={2.5} fill={color} />
      {spokes.map((l, i) => (
        <line key={i} {...l} stroke={color} strokeWidth={3} strokeLinecap="round" />
      ))}
    </g>
  );
}

function DetailRow({
  x,
  width,
  centerY,
  caption,
  value,
}: {
  x: number;
  width: number;
  centerY: number;
  caption: string;
  value: string;
}) {
  return (
    <>
      <text x={x} y={centerY + 4} fill={MUTED} fontSize={12} fontFamily={FONT}>
        {caption}
      </text>
      <text
        x={x + width}
        y={centerY + 5}
        fill={TEXT}
        fontSize={16}
        fontFamily={FONT}
        textAnchor="end"
      >
        {clip(value, Math.max(6, Math.floor((width - 76) / 9.5)))}
      </text>
    </>
  );
}

function StatusDetailScreen({ p }: { p: PrinterLive | undefined }) {
  const state = (p?.state || 'IDLE').toUpperCase();
  const color = stateColor(state);
  const { imgSrc, onError } = usePrinterMedia(p);
  const progress = Math.max(0, Math.min(100, Math.round(Number(p?.progress) || 0)));
  const job = p?.job_name || '';
  const name = p?.name || 'Printer';
  const nozzle =
    (p?.temp_nozzle_t ?? 0) > 0.5
      ? `${trimNum(p?.temp_nozzle ?? 0)}°C / ${trimNum(p?.temp_nozzle_t ?? 0)}°C`
      : `${trimNum(p?.temp_nozzle ?? 0)}°C`;
  const bed =
    (p?.temp_bed_t ?? 0) > 0.5
      ? `${trimNum(p?.temp_bed ?? 0)}°C / ${trimNum(p?.temp_bed_t ?? 0)}°C`
      : `${trimNum(p?.temp_bed ?? 0)}°C`;
  const chamber = `${trimNum(p?.temp_chamber ?? 0)}°C`;
  const layers = `${p?.layer_cur ?? 0} / ${p?.layer_total ?? 0}`;
  const remain = remainingText(p?.remaining_min ?? 0, false);
  const speed = `${trimNum(p?.speed_pct ?? 0)}%`;
  const plate = String(p?.plate_num || 1);
  const active = state === 'RUNNING' || state === 'PAUSE' || state === 'PREPARE';
  const paused = state === 'PAUSE';

  // Detail rows inside the content area (display y = 46 + root offsets)
  const rowY = [126, 174, 222, 270, 318];
  const colW = 231;
  const col2X = 261;

  return (
    <svg className="vb-display-svg" viewBox="0 0 800 480" role="img" aria-label="ViewBuddy Display">
      <rect x={0} y={0} width={800} height={480} fill={BG} />

      {/* Global header */}
      <rect x={0} y={0} width={800} height={40} fill={BAR} />
      <image href={wordmarkUrl} x={8} y={7} width={128} height={26} preserveAspectRatio="xMinYMid meet" />
      <text x={400} y={27} fill={TEXT} fontSize={18} fontWeight={700} fontFamily={FONT} textAnchor="middle">
        BambuTagger ViewBuddy
      </text>
      <WifiIcon x={720} y={6} color={ACCENT} size={28} />
      <g>
        <path d="M764 20c9-10 23-10 32 0-9 10-23 10-32 0z" fill="none" stroke={ACCENT} strokeWidth={2.2} strokeLinejoin="round" />
        <circle cx={780} cy={20} r={3.6} fill={ACCENT} />
      </g>

      {/* Content root (y=46) */}
      {/* Top bar: job name + state */}
      <rect x={0} y={46} width={800} height={36} fill={BAR} />
      <text
        x={12}
        y={46 + 25}
        fill={job ? TEXT : MUTED}
        fontSize={24}
        fontFamily={FONT}
      >
        {clip(job || 'No active print', 40)}
      </text>
      <circle cx={621} cy={46 + 18} r={5} fill={color} />
      <text
        x={788}
        y={46 + 22}
        fill={color}
        fontSize={16}
        fontFamily={FONT}
        textAnchor="end"
      >
        {stateLabel(state)}
      </text>

      {/* Progress bar */}
      <rect x={12} y={90} width={776} height={10} rx={4} fill={BORDER} />
      {progress > 0 ? (
        <rect x={12} y={90} width={(776 * progress) / 100} height={10} rx={4} fill={color} />
      ) : null}

      {/* Detail rows */}
      <DetailRow x={12} width={480} centerY={rowY[0]} caption="Printer" value={name} />
      <DetailRow x={12} width={colW} centerY={rowY[1]} caption="Nozzle" value={nozzle} />
      <DetailRow x={col2X} width={colW} centerY={rowY[1]} caption="Bed" value={bed} />
      <DetailRow x={12} width={colW} centerY={rowY[2]} caption="Progress" value={`${progress}%`} />
      <DetailRow x={col2X} width={colW} centerY={rowY[2]} caption="Remaining" value={remain} />
      <DetailRow x={12} width={colW} centerY={rowY[3]} caption="Chamber" value={chamber} />
      <DetailRow x={col2X} width={colW} centerY={rowY[3]} caption="Layers" value={layers} />
      <DetailRow x={12} width={colW} centerY={rowY[4]} caption="Speed" value={speed} />
      <DetailRow x={col2X} width={colW} centerY={rowY[4]} caption="Plate" value={plate} />

      {/* Preview card */}
      <defs>
        <clipPath id="vb-detail-preview">
          <rect x={516} y={116} width={264} height={264} rx={6} />
        </clipPath>
      </defs>
      <rect x={508} y={108} width={280} height={280} rx={8} fill={BAR} stroke={BORDER} strokeWidth={1} />
      {imgSrc ? (
        <image
          href={imgSrc}
          x={516}
          y={116}
          width={264}
          height={264}
          preserveAspectRatio="xMidYMid slice"
          clipPath="url(#vb-detail-preview)"
          onError={onError}
        />
      ) : (
        <ThumbPlaceholder cx={648} cy={248} size={44} />
      )}

      {/* Control buttons */}
      {active ? (
        <>
          <rect
            x={12}
            y={346}
            width={168}
            height={40}
            rx={6}
            fill={paused ? ACCENT_DARK : AMBER}
            stroke={paused ? ACCENT : AMBER}
            strokeWidth={1}
          />
          {paused ? (
            <path d="M69 358l12 8-12 8z" fill={TEXT} />
          ) : (
            <>
              <rect x={63} y={359} width={4} height={14} fill={TEXT} />
              <rect x={71} y={359} width={4} height={14} fill={TEXT} />
            </>
          )}
          <text x={104} y={372} fill={TEXT} fontSize={16} fontFamily={FONT} textAnchor="middle">
            {paused ? 'Resume' : 'Pause'}
          </text>

          <rect x={190} y={346} width={148} height={40} rx={6} fill={RED_BG} stroke={RED} strokeWidth={1} />
          <rect x={229} y={360} width={11} height={11} fill={RED_SOFT} />
          <text x={276} y={372} fill={RED_SOFT} fontSize={16} fontFamily={FONT} textAnchor="middle">
            Stop Print
          </text>
        </>
      ) : null}

      {/* Status strip */}
      <rect x={0} y={400} width={800} height={26} fill={BAR} stroke={BORDER} strokeWidth={1} />
      <circle cx={14} cy={413} r={4} fill={ACCENT_DARK} />
      <text x={400} y={418} fill={ACCENT} fontSize={12} fontFamily={FONT} textAnchor="middle">
        System Ready
      </text>

      {/* Bottom navigation */}
      <rect x={0} y={432} width={800} height={48} fill={BAR} />
      <rect x={0} y={432} width={266.67} height={48} fill={BG} />
      <path d="M133 441l11 10v11h-8v-6h-6v6h-8v-11z" fill={ACCENT} />
      <text x={133} y={478} fill={ACCENT} fontSize={12} fontFamily={FONT} textAnchor="middle">
        Status
      </text>
      <GearIcon cx={400} cy={451} color={DIM} />
      <text x={400} y={478} fill={DIM} fontSize={12} fontFamily={FONT} textAnchor="middle">
        Printer
      </text>
      <WifiIcon x={654} y={439} color={DIM} size={24} />
      <text x={666} y={478} fill={DIM} fontSize={12} fontFamily={FONT} textAnchor="middle">
        WiFi
      </text>
    </svg>
  );
}

/** 800×480 display preview mirroring the ViewBuddy status screen. */
export function ViewBuddyDisplayPreview({
  status,
  config,
}: {
  status: StatusResponse;
  config: ConfigResponse | null;
}) {
  const n = status.network;
  const printers = (status.printers || []).slice(0, 4);
  const count = printers.length;
  const configured = config?.printerCount ?? count;
  const wifiOk = n.staConnected;
  const mqttOk = wifiOk && configured > 0;

  // The firmware opens the single-printer detail screen directly when only one
  // printer is configured; the overview grid is used for two or more.
  if (configured <= 1) {
    return (
      <>
        <div className="vb-display-stage" aria-label="Display-Vorschau">
          <div className="vb-display-frame">
            <StatusDetailScreen p={printers[0]} />
          </div>
        </div>
        <div className="vb-display-caption">
          <span>Display-Vorschau</span>
          <span>800 × 480 · Drucker</span>
        </div>
      </>
    );
  }

  const statusColor = !wifiOk ? AMBER : !mqttOk ? AMBER : ACCENT;
  const statusText = !wifiOk ? 'Connecting to WiFi...' : !mqttOk ? 'Waiting for printer...' : 'System Ready';
  const ledColor = wifiOk && mqttOk ? ACCENT_DARK : AMBER;

  const cols = count === 1 ? 1 : 2;
  const rows = count <= 2 ? Math.max(1, count) : 2;
  const compact = rows > 1;
  const pad = 8;
  const gap = 8;
  const titleH = 28;
  const contentY = 46;
  const contentH = 348;
  const areaH = contentH - titleH;
  const cw = count > 0 ? Math.floor((800 - pad * 2 - gap * (cols - 1)) / cols) : 0;
  const ch = count > 0 ? Math.floor((areaH - pad * 2 - gap * (rows - 1)) / rows) : 0;

  return (
    <>
      <div className="vb-display-stage" aria-label="Display-Vorschau">
        <div className="vb-display-frame">
          <svg className="vb-display-svg" viewBox="0 0 800 480" role="img" aria-label="ViewBuddy Display">
            <rect x={0} y={0} width={800} height={480} fill={BG} />

            {/* Header */}
            <rect x={0} y={0} width={800} height={40} fill={BAR} />
            <image href={wordmarkUrl} x={8} y={7} width={128} height={26} preserveAspectRatio="xMinYMid meet" />
            <text x={400} y={27} fill={TEXT} fontSize={18} fontWeight={700} fontFamily={FONT} textAnchor="middle">
              BambuTagger ViewBuddy
            </text>
            <WifiIcon x={720} y={6} color={wifiOk ? ACCENT : AMBER} size={28} />
            <g opacity={1}>
              <path
                d="M764 20c8-9 24-9 32 0-8 9-24 9-32 0z"
                fill="none"
                stroke={mqttOk ? ACCENT : DIM}
                strokeWidth={2.2}
                strokeLinejoin="round"
              />
              <circle cx={780} cy={20} r={3.6} fill={mqttOk ? ACCENT : DIM} />
              {!mqttOk ? (
                <line x1={762} y1={8} x2={798} y2={32} stroke={DIM} strokeWidth={2.2} strokeLinecap="round" />
              ) : null}
            </g>

            {/* Content */}
            <rect x={0} y={contentY} width={800} height={titleH} fill={BAR} />
            <text x={400} y={contentY + 20} fill={ACCENT} fontSize={20} fontFamily={FONT} textAnchor="middle">
              Status
            </text>

            {count === 0 ? (
              <text x={400} y={220} fill={MUTED} fontSize={20} fontFamily={FONT} textAnchor="middle">
                No printers configured
              </text>
            ) : (
              printers.map((p, i) => {
                const col = i % cols;
                const row = Math.floor(i / cols);
                const x = pad + col * (cw + gap);
                const y = contentY + titleH + pad + row * (ch + gap);
                return <PrinterCard key={p.idx ?? i} p={p} x={x} y={y} w={cw} h={ch} compact={compact} />;
              })
            )}

            {/* Status strip */}
            <rect x={0} y={400} width={800} height={26} fill={BAR} stroke={BORDER} strokeWidth={1} />
            <circle cx={14} cy={413} r={4} fill={ledColor} />
            <text x={400} y={418} fill={statusColor} fontSize={12} fontFamily={FONT} textAnchor="middle">
              {statusText}
            </text>

            {/* Bottom navigation */}
            <rect x={0} y={432} width={800} height={48} fill={BAR} />
            <rect x={0} y={432} width={266.67} height={48} fill={BG} />
            <path
              d="M133 441l11 10v11h-8v-6h-6v6h-8v-11z"
              fill={ACCENT}
            />
            <text x={133} y={478} fill={ACCENT} fontSize={12} fontFamily={FONT} textAnchor="middle">
              Status
            </text>
            <GearIcon cx={400} cy={451} color={DIM} />
            <text x={400} y={478} fill={DIM} fontSize={12} fontFamily={FONT} textAnchor="middle">
              Printer
            </text>
            <WifiIcon x={654} y={439} color={DIM} size={24} />
            <text x={666} y={478} fill={DIM} fontSize={12} fontFamily={FONT} textAnchor="middle">
              WiFi
            </text>
          </svg>
        </div>
      </div>
      <div className="vb-display-caption">
        <span>Display-Vorschau</span>
        <span>800 × 480 · Status</span>
      </div>
    </>
  );
}
