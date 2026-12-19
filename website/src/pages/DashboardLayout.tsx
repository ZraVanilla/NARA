import { useCallback, useEffect, useState } from 'react';
import { motion, useReducedMotion } from 'motion/react';
import {
  BookOpen,
  Code2,
  Cpu,
  Home,
  LayoutDashboard,
  LogOut,
  Menu,
  Mic,
  Settings,
  X,
  Zap,
} from 'lucide-react';
import { connectNaraWebSocket, naraApi } from '../api/client';
import type { DashboardTab, Device, User } from '../types/nara';
import { BelajarView } from './dashboard/BelajarView';
import { CodingLabView } from './dashboard/CodingLabView';
import { DevicesView } from './dashboard/DevicesView';
import { LatihanView } from './dashboard/LatihanView';
import { OverviewView } from './dashboard/OverviewView';
import { SettingsView } from './dashboard/SettingsView';
import { TutorView } from './dashboard/TutorView';
import './dashboard/dashboard.css';
import './dashboard/tft-theme.css';

interface DashboardLayoutProps {
  user: User;
  onUserUpdated: (user: User) => void;
  onLogout: () => Promise<void>;
  onGoLanding: () => void;
}

const NAV_ITEMS: { id: DashboardTab; label: string; icon: typeof LayoutDashboard }[] = [
  { id: 'overview', label: 'Beranda', icon: LayoutDashboard },
  { id: 'belajar', label: 'Belajar', icon: BookOpen },
  { id: 'latihan', label: 'Latihan', icon: Zap },
  { id: 'coding', label: 'Coding Lab', icon: Code2 },
  { id: 'tutor', label: 'Tutor AI', icon: Mic },
  { id: 'devices', label: 'Perangkat', icon: Cpu },
  { id: 'settings', label: 'Pengaturan', icon: Settings },
];

const MOBILE_NAV = NAV_ITEMS.filter(({ id }) => ['overview', 'belajar', 'latihan', 'tutor'].includes(id));

export function DashboardLayout({
  user,
  onUserUpdated,
  onLogout,
  onGoLanding,
}: DashboardLayoutProps) {
  const [tab, setTab] = useState<DashboardTab>('overview');
  const [mobileOpen, setMobileOpen] = useState(false);
  const [devices, setDevices] = useState<Device[]>([]);
  const [tutorPrefill, setTutorPrefill] = useState('');
  const [materialId, setMaterialId] = useState<number | null>(null);
  const reducedMotion = useReducedMotion();

  const refreshDevices = useCallback(async () => {
    try {
      const res = await naraApi.listDevices();
      setDevices(res.items || []);
    } catch {
      // keep previous device list
    }
  }, []);

  useEffect(() => {
    refreshDevices();
  }, [refreshDevices]);

  // Realtime WebSocket for device status / mode updates
  useEffect(() => {
    const ws = connectNaraWebSocket((msg) => {
      if (msg.event && String(msg.event).includes('device')) {
        refreshDevices();
      }
    });
    const ping = window.setInterval(() => {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send('ping');
      }
    }, 25000);
    return () => {
      window.clearInterval(ping);
      ws?.close();
    };
  }, [refreshDevices]);

  const onlineCount = devices.filter((d) => d.status?.toLowerCase() === 'online').length;

  function handleSelectTab(next: DashboardTab) {
    setMaterialId(null);
    setTab(next);
    setMobileOpen(false);
    if (next !== tab) window.scrollTo({ top: 0, behavior: 'instant' });
  }

  function handleContinue(materialId: number | null) {
    handleSelectTab('belajar');
    setMaterialId(materialId);
  }

  function handleAskTutor(prompt: string) {
    setTutorPrefill(prompt);
    handleSelectTab('tutor');
  }

  const sidebarContent = (
    <div className="dash-sidebar flex h-full flex-col justify-between overflow-y-auto px-4 py-5 text-slate-200">
      <div>
        <div className="mb-7 flex items-center justify-between px-2">
          <button type="button" onClick={onGoLanding} className="flex items-center gap-2.5">
            <img src={tab === 'belajar' ? '/nara-logo-dark.png' : '/nara-logo-white.png'} alt="NARA" className="h-6 w-auto" />
          </button>
          <button
            type="button"
            aria-label="Tutup menu"
            onClick={() => setMobileOpen(false)}
            className="rounded-lg p-1.5 text-slate-400 hover:bg-white/[0.06] hover:text-white lg:hidden"
          >
            <X className="h-5 w-5" />
          </button>
        </div>

        <nav className="space-y-1" aria-label="Menu dashboard">
          {NAV_ITEMS.map((item) => {
            const Icon = item.icon;
            const active = tab === item.id;
            return (
              <button
                key={item.id}
                type="button"
                aria-current={active ? 'page' : undefined}
                onClick={() => handleSelectTab(item.id)}
                className="dash-nav-item flex w-full items-center justify-between rounded-xl px-3.5 py-2.5 text-sm font-semibold"
              >
                <span className="flex items-center gap-3">
                  <Icon className="h-4 w-4" />
                  {item.label}
                </span>
                {item.id === 'devices' && onlineCount > 0 && (
                  <span
                    className={`rounded-full px-2 py-0.5 font-mono text-[10px] font-bold ${
                      active
                        ? 'bg-white/20 text-white'
                        : 'border border-emerald-400/25 bg-emerald-500/15 text-emerald-300'
                    }`}
                  >
                    {onlineCount} ON
                  </span>
                )}
              </button>
            );
          })}
        </nav>
      </div>

      <div className="dash-sidebar-footer space-y-2 border-t border-white/[0.07] pt-4">
        <button
          type="button"
          onClick={onGoLanding}
          className="flex w-full items-center gap-2.5 rounded-xl px-3.5 py-2 text-xs font-semibold text-slate-400 transition hover:bg-white/[0.05] hover:text-slate-100"
        >
          <Home className="h-4 w-4" />
          Halaman utama
        </button>

        <div className="dash-account-card flex items-center justify-between rounded-2xl border border-white/[0.07] bg-[#0B1D4D]/80 p-3">
          <div className="min-w-0">
            <p className="truncate text-xs font-bold text-white">{user.name}</p>
            <p className="truncate text-xs font-medium text-slate-300">
              {user.education_level?.split('-')[0] || 'Siswa'} {user.grade ? `· Kelas ${user.grade}` : ''}
            </p>
          </div>
          <button
            type="button"
            title="Keluar"
            onClick={onLogout}
            className="rounded-lg p-2 text-slate-400 transition hover:bg-rose-500/15 hover:text-rose-300"
          >
            <LogOut className="h-4 w-4" />
          </button>
        </div>
      </div>
    </div>
  );

  return (
    <div className="dash-shell flex min-h-[100dvh] text-slate-100" data-style={tab === 'belajar' ? 'tft-light' : undefined}>
      {/* Desktop Sidebar */}
      <aside className="dash-desktop-sidebar sticky top-0 hidden h-screen w-64 shrink-0 border-r border-white/[0.07] lg:block">
        {sidebarContent}
      </aside>

      {/* Mobile Drawer */}
      {mobileOpen && (
        <div className="fixed inset-0 z-50 flex lg:hidden">
          <div className="w-64 border-r border-white/10 shadow-2xl">{sidebarContent}</div>
          <button
            type="button"
            aria-label="Tutup menu"
            className="flex-1 bg-black/60 backdrop-blur-xs"
            onClick={() => setMobileOpen(false)}
          />
        </div>
      )}

      {/* Main Content Area */}
      <div className="flex min-w-0 flex-1 flex-col">
        {/* Topbar */}
        <header className="dash-topbar sticky top-0 z-30 flex h-16 items-center justify-between gap-2 border-b border-white/[0.07] px-4 sm:px-7">
          <div className="flex items-center gap-3">
            <button
              type="button"
              aria-label="Buka menu dashboard"
              aria-expanded={mobileOpen}
              onClick={() => setMobileOpen(true)}
              className="rounded-xl p-2 text-slate-300 hover:bg-white/[0.06] lg:hidden"
            >
              <Menu className="h-5 w-5" />
            </button>
            <span className="text-base font-bold tracking-tight text-white">
              {NAV_ITEMS.find((n) => n.id === tab)?.label}
            </span>
          </div>

          <div className="flex items-center gap-2.5">
            <button
              type="button"
              onClick={() => handleSelectTab('devices')}
              data-state={onlineCount > 0 ? 'online' : devices.length ? 'offline' : 'unpaired'}
              className={`dash-device-status inline-flex items-center gap-2 rounded-full border px-3 py-1.5 text-xs font-semibold transition ${
                onlineCount > 0
                  ? 'border-emerald-400/25 bg-emerald-500/10 text-emerald-300'
                  : 'border-white/10 bg-white/[0.04] text-slate-400 hover:border-blue-400/35 hover:text-slate-200'
              }`}
            >
              <span
                className={`h-2 w-2 rounded-full ${
                  onlineCount > 0 ? 'bg-emerald-400 shadow-[0_0_8px_#34d399]' : 'bg-slate-500'
                }`}
              />
              {onlineCount > 0 ? `Konsol online (${onlineCount})` : devices.length ? 'Konsol offline' : 'Pasangkan konsol'}
            </button>
          </div>
        </header>

        <main className="mx-auto w-full max-w-[1300px] flex-1 p-4 pb-24 sm:px-7 sm:pt-7 lg:pb-7">
          <motion.div
            key={tab}
            initial={reducedMotion ? false : { opacity: 0, y: 10 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ duration: 0.25, ease: [0.22, 1, 0.36, 1] }}
          >
            {tab === 'overview' && (
              <OverviewView user={user} devices={devices} onNavigate={handleSelectTab} onContinue={handleContinue} />
            )}
            {tab === 'devices' && <DevicesView devices={devices} onRefresh={refreshDevices} />}
            {tab === 'belajar' && <BelajarView user={user} devices={devices} initialMaterialId={materialId} onAskTutor={handleAskTutor} />}
            {tab === 'latihan' && <LatihanView user={user} onAskTutor={handleAskTutor} onOpenMaterial={handleContinue} />}
            {tab === 'coding' && (
              <CodingLabView user={user} devices={devices} onAskDoctor={handleAskTutor} />
            )}
            {tab === 'tutor' && (
              <TutorView
                user={user}
                prefillPrompt={tutorPrefill}
                onClearPrefill={() => setTutorPrefill('')}
              />
            )}
            {tab === 'settings' && <SettingsView user={user} onUserUpdated={onUserUpdated} />}
          </motion.div>
        </main>
        <nav aria-label="Akses cepat dashboard" className="dash-bottom-nav fixed inset-x-0 bottom-0 z-30 grid grid-cols-4 border-t border-blue-200/15 px-2 pt-1 pb-[max(0.25rem,env(safe-area-inset-bottom))] lg:hidden">
          {MOBILE_NAV.map(({ id, label, icon: Icon }) => (
            <button key={id} type="button" aria-current={tab === id ? 'page' : undefined} onClick={() => handleSelectTab(id)} className="dash-nav-item flex min-h-13 flex-col items-center justify-center gap-1 rounded-xl text-xs font-semibold">
              <Icon className="h-4 w-4" aria-hidden="true" /> {label}
            </button>
          ))}
        </nav>
      </div>
    </div>
  );
}
