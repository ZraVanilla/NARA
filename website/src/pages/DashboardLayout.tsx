import { useCallback, useEffect, useState } from 'react';
import { motion } from 'motion/react';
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

interface DashboardLayoutProps {
  user: User;
  onUserUpdated: (user: User) => void;
  onLogout: () => Promise<void>;
  onGoLanding: () => void;
}

const NAV_ITEMS: { id: DashboardTab; label: string; icon: typeof LayoutDashboard }[] = [
  { id: 'overview', label: 'Overview', icon: LayoutDashboard },
  { id: 'devices', label: 'Device Hub', icon: Cpu },
  { id: 'belajar', label: 'Belajar', icon: BookOpen },
  { id: 'latihan', label: 'Latihan', icon: Zap },
  { id: 'coding', label: 'Coding Lab', icon: Code2 },
  { id: 'tutor', label: 'AI Tutor', icon: Mic },
  { id: 'settings', label: 'Pengaturan', icon: Settings },
];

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
    setTab(next);
    setMobileOpen(false);
  }

  function handleAskDoctor(prompt: string) {
    setTutorPrefill(prompt);
    setTab('tutor');
  }

  const sidebarContent = (
    <div className="flex h-full flex-col justify-between bg-white px-4 py-5">
      <div>
        <div className="mb-6 flex items-center justify-between px-2">
          <button type="button" onClick={onGoLanding} className="flex items-center gap-2">
            <img src="/nara-logo-blue.png" alt="NARA" className="h-7 w-auto" />
          </button>
          <button
            type="button"
            onClick={() => setMobileOpen(false)}
            className="rounded-lg p-1.5 text-slate-400 hover:bg-slate-100 lg:hidden"
          >
            <X className="h-5 w-5" />
          </button>
        </div>

        <nav className="space-y-1">
          {NAV_ITEMS.map((item) => {
            const Icon = item.icon;
            const active = tab === item.id;
            return (
              <button
                key={item.id}
                type="button"
                onClick={() => handleSelectTab(item.id)}
                className={`flex w-full items-center justify-between rounded-xl px-3.5 py-2.5 text-sm font-bold transition ${
                  active
                    ? 'bg-blue-600 text-white shadow-sm shadow-blue-600/20'
                    : 'text-slate-600 hover:bg-slate-100 hover:text-slate-900'
                }`}
              >
                <span className="flex items-center gap-3">
                  <Icon className="h-4 w-4" />
                  {item.label}
                </span>
                {item.id === 'devices' && onlineCount > 0 && (
                  <span
                    className={`rounded-full px-2 py-0.5 text-[10px] font-extrabold ${
                      active ? 'bg-white/20 text-white' : 'bg-emerald-100 text-emerald-700'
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

      <div className="space-y-2 border-t border-slate-100 pt-4">
        <button
          type="button"
          onClick={onGoLanding}
          className="flex w-full items-center gap-2.5 rounded-xl px-3.5 py-2 text-xs font-bold text-slate-500 transition hover:bg-slate-100 hover:text-slate-800"
        >
          <Home className="h-4 w-4" />
          Halaman Beranda
        </button>

        <div className="flex items-center justify-between rounded-2xl bg-slate-50 p-3">
          <div className="min-w-0">
            <p className="truncate text-xs font-extrabold text-slate-900">{user.name}</p>
            <p className="truncate text-[11px] font-semibold text-slate-500">
              {user.education_level || 'Siswa'} {user.grade ? `• Kls ${user.grade}` : ''}
            </p>
          </div>
          <button
            type="button"
            title="Keluar"
            onClick={onLogout}
            className="rounded-lg p-2 text-slate-400 transition hover:bg-rose-50 hover:text-rose-600"
          >
            <LogOut className="h-4 w-4" />
          </button>
        </div>
      </div>
    </div>
  );

  return (
    <div className="flex min-h-screen bg-slate-50">
      {/* Desktop Sidebar */}
      <aside className="sticky top-0 hidden h-screen w-64 shrink-0 border-r border-slate-200 lg:block">
        {sidebarContent}
      </aside>

      {/* Mobile Drawer */}
      {mobileOpen && (
        <div className="fixed inset-0 z-50 flex lg:hidden">
          <div className="w-64 shadow-2xl">{sidebarContent}</div>
          <div
            className="flex-1 bg-slate-900/40 backdrop-blur-xs"
            onClick={() => setMobileOpen(false)}
          />
        </div>
      )}

      {/* Main Content Area */}
      <div className="flex min-w-0 flex-1 flex-col">
        {/* Topbar */}
        <header className="sticky top-0 z-30 flex h-16 items-center justify-between border-b border-slate-200 bg-white/90 px-4 backdrop-blur-md sm:px-6">
          <div className="flex items-center gap-3">
            <button
              type="button"
              onClick={() => setMobileOpen(true)}
              className="rounded-xl p-2 text-slate-600 hover:bg-slate-100 lg:hidden"
            >
              <Menu className="h-5 w-5" />
            </button>
            <span className="text-sm font-extrabold text-slate-900">
              {NAV_ITEMS.find((n) => n.id === tab)?.label}
            </span>
          </div>

          <div className="flex items-center gap-2.5">
            <button
              type="button"
              onClick={() => handleSelectTab('devices')}
              className={`inline-flex items-center gap-2 rounded-full border px-3 py-1.5 text-xs font-bold transition ${
                onlineCount > 0
                  ? 'border-emerald-200 bg-emerald-50 text-emerald-700'
                  : 'border-slate-200 bg-slate-50 text-slate-500 hover:border-blue-300'
              }`}
            >
              <span
                className={`h-2 w-2 rounded-full ${
                  onlineCount > 0 ? 'bg-emerald-500' : 'bg-slate-400'
                }`}
              />
              {onlineCount > 0 ? `Konsol Online (${onlineCount})` : 'Konsol Belum Terhubung'}
            </button>
          </div>
        </header>

        <main className="mx-auto w-full max-w-6xl flex-1 p-4 sm:p-6">
          <motion.div
            key={tab}
            initial={{ opacity: 0, y: 10 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ duration: 0.25, ease: [0.22, 1, 0.36, 1] }}
          >
            {tab === 'overview' && (
              <OverviewView user={user} devices={devices} onNavigate={handleSelectTab} />
            )}
            {tab === 'devices' && <DevicesView devices={devices} onRefresh={refreshDevices} />}
            {tab === 'belajar' && <BelajarView user={user} devices={devices} />}
            {tab === 'latihan' && <LatihanView user={user} />}
            {tab === 'coding' && (
              <CodingLabView user={user} devices={devices} onAskDoctor={handleAskDoctor} />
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
      </div>
    </div>
  );
}
