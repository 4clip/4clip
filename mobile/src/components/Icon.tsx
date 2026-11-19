import { colors } from '../theme/tokens';
import Svg, { Circle, Line, Path, Rect } from 'react-native-svg';

export type IconName =
  | 'inputs'
  | 'audio'
  | 'hymn'
  | 'connection'
  | 'camera'
  | 'screen'
  | 'video'
  | 'image'
  | 'plugin'
  | 'wifi'
  | 'check'
  | 'close'
  | 'chevron'
  | 'forward'
  | 'back'
  | 'cut'
  | 'fade'
  | 'lock'
  | 'unlock'
  | 'volume'
  | 'mute'
  | 'link'
  | 'qr'
  | 'flash'
  | 'refresh'
  | 'warning'
  | 'computer'
  | 'eye'
  | 'eyeOff'
  | 'minus'
  | 'plus';

interface IconProps {
  name: IconName;
  size?: number;
  color?: string;
}

export function Icon({ name, size = 20, color = colors.text }: IconProps) {
  const common = { stroke: color, strokeWidth: 1.8, strokeLinecap: 'round' as const, strokeLinejoin: 'round' as const };
  switch (name) {
    case 'inputs':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Rect x="3" y="4" width="8" height="7" rx="1.5" /><Rect x="13" y="4" width="8" height="7" rx="1.5" /><Rect x="3" y="13" width="8" height="7" rx="1.5" /><Rect x="13" y="13" width="8" height="7" rx="1.5" /></Svg>;
    case 'audio':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M4 7h10M18 7h2M4 17h4M12 17h8" /><Circle cx="16" cy="7" r="2" /><Circle cx="10" cy="17" r="2" /></Svg>;
    case 'hymn':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M5 4h11a3 3 0 0 1 3 3v13H8a3 3 0 0 1-3-3z" /><Path d="M5 17a3 3 0 0 1 3-3h11" /></Svg>;
    case 'connection':
    case 'wifi':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M2 9a15 15 0 0 1 20 0M5.5 12.5a10 10 0 0 1 13 0M9 16a5 5 0 0 1 6 0" /><Circle cx="12" cy="20" r="1" /></Svg>;
    case 'camera':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="m15 10 5-2.5a1 1 0 0 1 1.5.9v7.2a1 1 0 0 1-1.5.9L15 14" /><Rect x="3" y="6" width="12" height="12" rx="2" /></Svg>;
    case 'screen':
    case 'computer':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Rect x="3" y="4" width="18" height="14" rx="2" /><Path d="M8 22h8M12 18v4" /></Svg>;
    case 'video':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Rect x="3" y="4" width="18" height="16" rx="2" /><Path d="m10 8 6 4-6 4z" /></Svg>;
    case 'image':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Rect x="3" y="4" width="18" height="16" rx="2" /><Circle cx="8" cy="9" r="1.5" /><Path d="m4 17 5-5 3 3 3-4 5 6" /></Svg>;
    case 'plugin':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M9 3v3M15 3v3M9 18v3M15 18v3M3 9h3M3 15h3M18 9h3M18 15h3" /><Rect x="6" y="6" width="12" height="12" rx="2" /></Svg>;
    case 'check':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path strokeWidth={2.5} d="m5 12 5 5L19 7" /></Svg>;
    case 'close':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="m6 6 12 12M18 6 6 18" /></Svg>;
    case 'chevron':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="m9 5 7 7-7 7" /></Svg>;
    case 'forward':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M5 12h14m-6-6 6 6-6 6" /></Svg>;
    case 'back':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M19 12H5m6 6-6-6 6-6" /></Svg>;
    case 'cut':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Circle cx="6" cy="6" r="3" /><Circle cx="6" cy="18" r="3" /><Path d="m8.1 8.1 11.8 11.8M14.8 9.2l5.1-5.1M8.1 15.9l3-3" /></Svg>;
    case 'fade':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M4 7h16M4 12h12M4 17h8" /></Svg>;
    case 'lock':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Rect x="4" y="10" width="16" height="11" rx="2" /><Path d="M8 10V7a4 4 0 1 1 8 0v3" /></Svg>;
    case 'unlock':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Rect x="4" y="10" width="16" height="11" rx="2" /><Path d="M8 10V7a4 4 0 0 1 7.5-2" /></Svg>;
    case 'volume':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M4 10v4h4l5 4V6l-5 4zM16 9a5 5 0 0 1 0 6M18.5 6.5a9 9 0 0 1 0 11" /></Svg>;
    case 'mute':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M4 10v4h4l5 4V6l-5 4zM17 9l5 6m0-6-5 6" /></Svg>;
    case 'link':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M10 13a5 5 0 0 0 7.1 0l3-3A5 5 0 0 0 13 2.9l-1.7 1.7M14 11a5 5 0 0 0-7.1 0l-3 3A5 5 0 0 0 11 21.1l1.7-1.7" /></Svg>;
    case 'qr':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Rect x="3" y="3" width="7" height="7" rx="1" /><Rect x="14" y="3" width="7" height="7" rx="1" /><Rect x="3" y="14" width="7" height="7" rx="1" /><Path d="M14 14h3v3h-3zM20 14v2M20 20h-3v-3M14 20v1" /></Svg>;
    case 'flash':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="m13 2-9 12h7l-1 8 10-13h-7z" /></Svg>;
    case 'refresh':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M20 7v5h-5M4 17v-5h5" /><Path d="M5.5 9a7 7 0 0 1 11.8-2L20 12M4 12l2.7 5a7 7 0 0 0 11.8-2" /></Svg>;
    case 'warning':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M12 3 2.8 19a1.5 1.5 0 0 0 1.3 2.2h15.8a1.5 1.5 0 0 0 1.3-2.2z" /><Path d="M12 9v5m0 3h.01" /></Svg>;
    case 'eye':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M2.5 12S6 6 12 6s9.5 6 9.5 6-3.5 6-9.5 6-9.5-6-9.5-6z" /><Circle cx="12" cy="12" r="2.5" /></Svg>;
    case 'eyeOff':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="m3 3 18 18M10.6 6.1A10 10 0 0 1 12 6c6 0 9.5 6 9.5 6a17 17 0 0 1-3.2 3.8M6.1 7.9A17 17 0 0 0 2.5 12S6 18 12 18a9.6 9.6 0 0 0 4-.9" /></Svg>;
    case 'minus':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Line x1="5" y1="12" x2="19" y2="12" /></Svg>;
    case 'plus':
      return <Svg width={size} height={size} viewBox="0 0 24 24" fill="none" {...common}><Path d="M12 5v14M5 12h14" /></Svg>;
  }
}
