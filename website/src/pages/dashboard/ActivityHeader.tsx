import type { ReactNode } from 'react';
import type { LucideIcon } from 'lucide-react';

interface ActivityHeaderProps {
  title: string;
  description: string;
  tone: 'lilac' | 'mint' | 'sky';
  icon: LucideIcon;
  action?: ReactNode;
}

export function ActivityHeader({ title, description, tone, icon: Icon, action }: ActivityHeaderProps) {
  return (
    <header className="dash-library-intro dash-activity-header" data-tone={tone}>
      <div>
        <h1>{title}</h1>
        <p>{description}</p>
        {action}
      </div>
      <div className="dash-library-art" aria-hidden="true"><Icon /><i /><i /></div>
    </header>
  );
}
