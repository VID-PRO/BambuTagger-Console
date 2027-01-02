import { useEffect, useState } from 'react';
import { Printer } from 'lucide-react';
import { formatEta, formatTemp, progressTone, stateLabelDe, stateTone } from '../lib/format';
import { useViewBuddy } from '../lib/store';
import type { PrinterLive } from '../lib/types';
import { Badge } from './ui';

export function PrinterCard({ printer }: { printer: PrinterLive }) {
  const k = useViewBuddy();
  const state = (printer.state || '').toUpperCase();
  const running = state === 'RUNNING';
  const progress = Math.max(0, Math.min(100, Math.round(printer.progress || 0)));

  // Preview box: alternate every 5 s between job thumbnail and live camera
  // still while a job is running/paused/finished (Knomi behaviour). Falls back
  // to the thumbnail permanently while no camera frame is available.
  const printLike = state === 'RUNNING' || state === 'PAUSE' || state === 'FINISH';
  const canAlt = printLike && printer.has_camera && printer.has_thumb;
  const [camPhase, setCamPhase] = useState(false);
  const [imgError, setImgError] = useState(false);

  useEffect(() => {
    setCamPhase(false);
  }, [printer.idx, printer.job_name, printer.plate_num]);

  useEffect(() => {
    setCamPhase(false);
    if (!canAlt) return;
    const timer = window.setInterval(() => setCamPhase((v) => !v), 5000);
    return () => window.clearInterval(timer);
  }, [canAlt, printer.idx]);

  useEffect(() => {
    setImgError(false);
  }, [printer.thumb_gen, printer.camera_gen, camPhase]);

  const showCamera = printLike && printer.has_camera && !imgError && (camPhase || !printer.has_thumb);
  const thumbSrc = printer.has_thumb ? k.thumbUrl(printer.idx, printer.thumb_gen) : '';
  const cameraSrc = printer.has_camera ? k.cameraUrl(printer.idx, printer.camera_gen) : '';
  const imgSrc = showCamera ? cameraSrc : thumbSrc;
  const name = printer.name || `Drucker ${printer.idx + 1}`;
  const jobLabel = printer.job_name || (running ? 'Druckauftrag läuft' : state === 'FINISH' ? 'Letzter Auftrag abgeschlossen' : 'Kein aktiver Druckauftrag');

  return (
    <article className="card printer-live-card">
      <header className="printer-live-head">
        <div>
          <div className="eyebrow">DRUCKER {printer.idx + 1}</div>
          <h3 className="printer-name">{name}</h3>
        </div>
        <Badge tone={stateTone(printer.state)} dot>{stateLabelDe(printer.state)}</Badge>
      </header>

      <div className="printer-live-body">
        <div className="thumb-box" aria-label={`${showCamera ? 'Kamera' : 'Vorschau'} ${name}`}>
          <span className="thumb-placeholder">
            <Printer size={26} />
            <small>{showCamera ? 'Kamera' : 'Vorschau'}</small>
          </span>
          {imgSrc && !imgError && (
            <img
              src={imgSrc}
              alt={showCamera ? `Kamera ${name}` : `Druckvorschau ${name}`}
              loading="lazy"
              onError={() => setImgError(true)}
            />
          )}
        </div>

        <div className="printer-live-main">
          <div className="printer-job" title={printer.job_name || undefined}>
            {jobLabel}
          </div>

          <div>
            <div className="printer-progress-top">
              <strong className="printer-progress-num">{progress}%</strong>
              <span className="muted small">
                {running ? `Noch ${formatEta(printer.remaining_min)}` : state === 'FINISH' ? 'Abgeschlossen' : 'Im Leerlauf'}
              </span>
            </div>
            <div className="progress">
              <div
                className={`progress-fill tone-${progressTone(printer.state)}`}
                style={{ width: `${progress}%` }}
              />
            </div>
          </div>

          <div className="printer-stat-grid">
            <div className="printer-stat">
              <span>Düse</span>
              <span>{formatTemp(printer.temp_nozzle, printer.temp_nozzle_t)}</span>
            </div>
            <div className="printer-stat">
              <span>Bett</span>
              <span>{formatTemp(printer.temp_bed, printer.temp_bed_t)}</span>
            </div>
            <div className="printer-stat">
              <span>Kammer</span>
              <span>{formatTemp(printer.temp_chamber)}</span>
            </div>
            <div className="printer-stat">
              <span>Schicht</span>
              <span>{printer.layer_total > 0 ? `${printer.layer_cur} / ${printer.layer_total}` : '—'}</span>
            </div>
            <div className="printer-stat">
              <span>Tempo</span>
              <span>{printer.speed_pct ? `${printer.speed_pct}%` : '—'}</span>
            </div>
            <div className="printer-stat">
              <span>WLAN</span>
              <span>{printer.wifi_signal ? `${printer.wifi_signal} dBm` : '—'}</span>
            </div>
          </div>

          <div className="printer-meta-line">
            <span>Platte {printer.plate_num || 1}</span>
            <span className="footer-sep">·</span>
            <span>{printer.sd_present ? 'SD-Karte erkannt' : 'Keine SD-Karte'}</span>
          </div>
        </div>
      </div>
    </article>
  );
}
