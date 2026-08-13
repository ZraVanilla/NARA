import { useEffect, useRef, useState } from 'react';
import { getWsUrl } from '../api/config';
import { getToken } from '../api/client';

// WebSocket realtime ke server NARA. Mendengarkan event device_status dkk.
// `onMessage` dipanggil untuk setiap pesan; hanya terpanggil saat screen aktif.
export function useRealtime(onMessage, enabled = true) {
  const wsRef = useRef(null);
  const handlerRef = useRef(onMessage);
  const [connected, setConnected] = useState(false);

  useEffect(() => {
    handlerRef.current = onMessage;
  }, [onMessage]);

  useEffect(() => {
    if (!enabled) return;
    let disposed = false;
    let retry = 0;

    const connect = async () => {
      const token = await getToken();
      if (!token || disposed) return;
      const ws = new WebSocket(`${getWsUrl()}?token=${encodeURIComponent(token)}`);
      wsRef.current = ws;

      ws.onopen = () => {
        if (disposed) return;
        setConnected(true);
        retry = 0;
      };

      ws.onmessage = (event) => {
        if (disposed) return;
        try {
          const msg = JSON.parse(event.data);
          handlerRef.current?.(msg);
        } catch {
          // pesan non-JSON diabaikan
        }
      };

      ws.onclose = () => {
        if (disposed) return;
        setConnected(false);
        const delay = Math.min(3000 * (retry + 1), 15000);
        retry += 1;
        setTimeout(connect, delay);
      };

      ws.onerror = () => {
        ws.close();
      };
    };

    connect();

    return () => {
      disposed = true;
      wsRef.current?.close();
      wsRef.current = null;
    };
  }, [enabled]);

  return { connected };
}