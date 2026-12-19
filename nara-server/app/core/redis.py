import time
import redis.asyncio as aioredis

from app.core.config import settings


class _InMemoryRedis:
    """Lightweight async in-memory Redis fallback for local dev when Redis is absent."""

    def __init__(self) -> None:
        self._kv: dict[str, tuple[str, float | None]] = {}
        self._sets: dict[str, tuple[set[str], float | None]] = {}

    def _expired(self, exp: float | None) -> bool:
        return exp is not None and time.monotonic() >= exp

    async def ping(self) -> bool:
        return True

    async def get(self, key: str) -> str | None:
        item = self._kv.get(key)
        if not item:
            return None
        val, exp = item
        if self._expired(exp):
            self._kv.pop(key, None)
            return None
        return val

    async def getdel(self, key: str) -> str | None:
        val = await self.get(key)
        self._kv.pop(key, None)
        return val

    async def setex(self, key: str, ttl: int, value: str) -> bool:
        self._kv[key] = (str(value), time.monotonic() + ttl)
        return True

    async def delete(self, *keys: str) -> int:
        removed = 0
        for k in keys:
            if k in self._kv:
                del self._kv[k]
                removed += 1
            if k in self._sets:
                del self._sets[k]
                removed += 1
        return removed

    async def incr(self, key: str) -> int:
        cur = await self.get(key)
        nxt = (int(cur) if cur is not None else 0) + 1
        exp = self._kv[key][1] if key in self._kv else None
        self._kv[key] = (str(nxt), exp)
        return nxt

    async def sadd(self, key: str, *values: str) -> int:
        entry = self._sets.get(key)
        if not entry or self._expired(entry[1]):
            s: set[str] = set()
            exp = None
        else:
            s, exp = entry
        before = len(s)
        for v in values:
            s.add(str(v))
        self._sets[key] = (s, exp)
        return len(s) - before

    async def srem(self, key: str, *values: str) -> int:
        entry = self._sets.get(key)
        if not entry or self._expired(entry[1]):
            return 0
        s, exp = entry
        before = len(s)
        for v in values:
            s.discard(str(v))
        self._sets[key] = (s, exp)
        return before - len(s)

    async def smembers(self, key: str) -> set[str]:
        entry = self._sets.get(key)
        if not entry or self._expired(entry[1]):
            self._sets.pop(key, None)
            return set()
        return set(entry[0])

    async def expire(self, key: str, ttl: int) -> bool:
        exp = time.monotonic() + ttl
        if key in self._kv:
            self._kv[key] = (self._kv[key][0], exp)
            return True
        if key in self._sets:
            self._sets[key] = (self._sets[key][0], exp)
            return True
        return False

    async def eval(self, script: str, numkeys: int, *args: str):
        # Supports refresh-token consume script used in app.auth.sessions
        if numkeys >= 1 and args:
            key = args[0]
            val = await self.get(key)
            if val is None:
                return None
            if val.startswith("used:"):
                return val
            await self.setex(key, 300, f"used:{val}")
            return val
        return None


if settings.REDIS_URL.startswith("memory://"):
    redis_client = _InMemoryRedis()
else:
    redis_client = aioredis.from_url(settings.REDIS_URL, decode_responses=True)


async def get_redis():
    return redis_client
