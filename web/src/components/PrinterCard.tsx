import { Printer } from 'lucide-react';
import { formatEta, formatTemp, progressTone, stateLabelDe, stateTone } from '../lib/format';
import { useConsole } from '../lib/store';
import type { PrinterLive } from '../lib/types';
import { Badge } from './ui';

export function PrinterCard({ printer }: { printer: PrinterLive }) {
  const k = useConsole();
  const state = (printer.state || '').toUpperCase();
  const running = state === 'RUNNING';
  const progress = Math.max(0, Math.min(100, Math.round(printer.progress || 0)));
  const thumbSrc = printer.has_thumb ? k.thumbUrl(printer.idx, printer.thumb_gen) : '';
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
        <div className="thumb-box" aria-label={`Vorschau ${name}`}>
          <span className="thumb-placeholder">
            <Printer size={26} />
            <small>Vorschau</small>
          </span>
          {thumbSrc && (
            <img
              src={thumbSrc}
              alt={`Druckvorschau ${name}`}
              loading="lazy"
              onError={(e) => {
                e.currentTarget.style.display = 'none';
              }}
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
