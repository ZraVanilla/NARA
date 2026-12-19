import { lazy, Suspense, useCallback, useEffect, useRef, useState } from 'react';
import { Loader2 } from 'lucide-react';
import { clearTokens, getAccessToken, naraApi } from './api/client';
import {
  type StripPhase,
  VerticalStripsTransition,
} from './components/ui/VerticalStripsTransition';
import { LandingPage } from './pages/LandingPage';
import type { User } from './types/nara';

const AuthPage = lazy(() => import('./pages/AuthPage').then((module) => ({ default: module.AuthPage })));
const DashboardLayout = lazy(() => import('./pages/DashboardLayout').then((module) => ({ default: module.DashboardLayout })));

type AppRoute = 'landing' | 'auth' | 'dashboard';

function readInitialRoute(): AppRoute {
  const hash = window.location.hash.replace(/^#/, '');
  if (hash.startsWith('/dashboard')) return 'dashboard';
  if (hash.startsWith('/auth')) return 'auth';
  return 'landing';
}

export function App() {
  const [route, setRoute] = useState<AppRoute>(readInitialRoute);
  const [authMode, setAuthMode] = useState<'login' | 'register'>('login');
  const [user, setUser] = useState<User | null>(null);
  const [booting, setBooting] = useState(true);

  // Vertical Strips Page Transition state
  const [stripPhase, setStripPhase] = useState<StripPhase>('idle');
  const timersRef = useRef<number[]>([]);

  const clearTimers = () => {
    timersRef.current.forEach((id) => window.clearTimeout(id));
    timersRef.current = [];
  };

  useEffect(() => () => clearTimers(), []);

  useEffect(() => {
    const token = getAccessToken();
    if (!token) {
      setBooting(false);
      return;
    }
    naraApi
      .getMe()
      .then((me) => {
        setUser(me);
        if (window.location.hash.startsWith('#/auth')) {
          setRoute('dashboard');
          window.location.hash = '#/dashboard';
        }
      })
      .catch(() => {
        clearTokens();
        if (window.location.hash.startsWith('#/dashboard')) {
          setRoute('auth');
        }
      })
      .finally(() => setBooting(false));
  }, []);

  const transitionTo = useCallback((next: AppRoute, beforeSwap?: () => void) => {
    const reduced =
      typeof window !== 'undefined' &&
      window.matchMedia?.('(prefers-reduced-motion: reduce)').matches;

    if (reduced) {
      beforeSwap?.();
      setRoute(next);
      window.location.hash = next === 'landing' ? '' : `#/${next}`;
      window.scrollTo({ top: 0 });
      return;
    }

    clearTimers();
    setStripPhase('covering');

    // Swap page right when all 7 vertical strips fully cover the viewport (~740ms)
    const swapId = window.setTimeout(() => {
      beforeSwap?.();
      setRoute(next);
      window.location.hash = next === 'landing' ? '' : `#/${next}`;
      window.scrollTo({ top: 0 });
      setStripPhase('revealing');

      // Clear overlay once all strips peel away (~780ms)
      const doneId = window.setTimeout(() => {
        setStripPhase('idle');
      }, 780);
      timersRef.current.push(doneId);
    }, 740);

    timersRef.current.push(swapId);
  }, []);

  useEffect(() => {
    const onHash = () => {
      const target = readInitialRoute();
      setRoute((cur) => (cur === target ? cur : target));
    };
    window.addEventListener('hashchange', onHash);
    return () => window.removeEventListener('hashchange', onHash);
  }, []);

  function handleGoAuth(mode: 'login' | 'register' = 'login') {
    transitionTo('auth', () => setAuthMode(mode));
  }

  function handleAuthenticated(u: User) {
    transitionTo('dashboard', () => setUser(u));
  }

  async function handleLogout() {
    await naraApi.logout();
    transitionTo('landing', () => setUser(null));
  }

  const loadingPage = (
      <div role="status" aria-label="Memuat NARA" className="flex min-h-screen items-center justify-center bg-[#08132c]">
        <div className="flex flex-col items-center gap-3">
          <img src="/nara-logo-white.png" alt="" className="h-8 w-auto" />
          <Loader2 className="h-5 w-5 animate-spin text-blue-600" />
        </div>
      </div>
  );

  if (booting) return loadingPage;

  let page: React.ReactNode;
  if (route === 'dashboard') {
    page = !user ? (
      <AuthPage
        initialMode="login"
        onBack={() => transitionTo('landing')}
        onAuthenticated={handleAuthenticated}
      />
    ) : (
      <DashboardLayout
        user={user}
        onUserUpdated={setUser}
        onLogout={handleLogout}
        onGoLanding={() => transitionTo('landing')}
      />
    );
  } else if (route === 'auth') {
    page = (
      <AuthPage
        initialMode={authMode}
        onBack={() => transitionTo('landing')}
        onAuthenticated={handleAuthenticated}
      />
    );
  } else {
    page = (
      <LandingPage
        user={user}
        onGoAuth={handleGoAuth}
        onGoDashboard={() => transitionTo('dashboard')}
      />
    );
  }

  return (
    <>
      <Suspense fallback={loadingPage}>{page}</Suspense>
      <VerticalStripsTransition phase={stripPhase} strips={7} />
    </>
  );
}
export default App;
