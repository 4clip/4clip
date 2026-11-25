import { useCallback, useEffect, useState } from 'react';
import { AppState } from 'react-native';
import { useFocusEffect } from 'expo-router';
import { HttpSnapshotSource } from '../api/HttpSnapshotSource';
import type { FourclipInput, FourclipState, FourclipTarget } from '../api/protocol';
import { getToken } from '../storage/fourclipStorage';
import type { SnapshotSource, SnapshotTarget } from '../api/SnapshotSource';

const LIVE_INTERVAL_MS = 333;
const THUMBNAIL_INTERVAL_MS = 2_000;

export function useSnapshotPolling(status: string, target: FourclipTarget | null, state: FourclipState): Record<string, string> {
  const [source] = useState<SnapshotSource>(() => new HttpSnapshotSource());
  const connectionKey = target ? `${target.host}:${target.port}:${target.httpPort}` : '';
  // Chaves estáveis: o estado muda a cada evento (até de áudio), e reiniciar todas as buscas de
  // imagem a cada fader mexido seria desperdício. Só recomeça quando muda o que aparece.
  const hasPreview = state.preview !== null;
  const hasProgram = state.program !== null;
  const inputIdsKey = state.inputs.map((input) => input.id).join(',');
  const [snapshots, setSnapshots] = useState<{ connectionKey: string; values: Record<string, string> }>({ connectionKey: '', values: {} });

  useEffect(() => {
    if (status !== 'connected') source.disconnect();
  }, [source, status]);

  useFocusEffect(useCallback(() => {
    if (status !== 'connected' || !target || target.httpPort === null) return undefined;
    let cancelled = false;
    let stopPolls: (() => void)[] = [];
    const stop = () => {
      for (const stopPolling of stopPolls) stopPolling();
      stopPolls = [];
      source.stopPolling();
    };
    const start = async () => {
      stop();
      let token: string | null;
      try { token = target.token || await getToken(target.host, target.port) } catch { return }
      if (!token || cancelled || AppState.currentState !== 'active') return;
      const enabled = await source.connect({ host: target.host, httpPort: target.httpPort, token });
      if (!enabled || cancelled || AppState.currentState !== 'active') return;
      setSnapshots((current) => ({ connectionKey, values: current.connectionKey === connectionKey ? current.values : {} }));
      const poll = (snapshotTarget: SnapshotTarget, key: string, interval: number) => {
        stopPolls.push(source.startPolling(snapshotTarget, (uri) => {
          setSnapshots((current) => {
            const values = { ...(current.connectionKey === connectionKey ? current.values : {}) };
            if (uri) values[key] = uri;
            else delete values[key];
            return { connectionKey, values };
          });
        }, interval));
      };
      if (hasPreview) poll('preview', 'preview', LIVE_INTERVAL_MS);
      if (hasProgram) poll('program', 'program', LIVE_INTERVAL_MS);
      for (const id of inputIdsKey ? inputIdsKey.split(',') : []) poll({ inputId: Number(id) }, `input:${id}`, THUMBNAIL_INTERVAL_MS);
    };
    const subscription = AppState.addEventListener('change', (next) => {
      if (next === 'active') void start();
      else stop();
    });
    void start();
    return () => {
      cancelled = true;
      stop();
      subscription.remove();
    };
  }, [connectionKey, hasPreview, hasProgram, inputIdsKey, source, status, target]));

  return snapshots.connectionKey === connectionKey ? snapshots.values : {};
}

export function inputSnapshot(input: FourclipInput, snapshots: Record<string, string>): string | undefined {
  return snapshots[`input:${input.id}`];
}
