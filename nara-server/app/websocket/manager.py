"""WebSocket connection manager for real-time events."""
import json
from typing import Optional
from fastapi import WebSocket, WebSocketDisconnect
from app.core.logging import get_logger

logger = get_logger(__name__)


class WSConnectionManager:
    """Manages WebSocket connections keyed by user_id."""

    EVENT_DEVICE_STATUS = "device_status"
    EVENT_DEVICE_SENSOR = "device_sensor"
    EVENT_PRACTICE_COMPLETE = "practice_complete"
    EVENT_PROGRESS_UPDATE = "progress_update"
    EVENT_NOTIFICATION = "notification"

    def __init__(self):
        self._connections: dict[int, list[WebSocket]] = {}

    async def connect(self, user_id: int, websocket: WebSocket):
        await websocket.accept()
        if user_id not in self._connections:
            self._connections[user_id] = []
        self._connections[user_id].append(websocket)
        logger.info("WebSocket connected", user_id=user_id, total=len(self._connections[user_id]))

    def disconnect(self, user_id: int, websocket: WebSocket):
        if user_id in self._connections:
            try:
                self._connections[user_id].remove(websocket)
            except ValueError:
                pass
            if not self._connections[user_id]:
                del self._connections[user_id]
        logger.info("WebSocket disconnected", user_id=user_id)

    async def send_to_user(self, user_id: int, event: str, data: dict | None = None):
        """Send an event to all connections of a specific user."""
        payload = json.dumps({"event": event, "data": data or {}})
        if user_id in self._connections:
            dead = []
            for ws in self._connections[user_id]:
                try:
                    await ws.send_text(payload)
                except Exception:
                    dead.append(ws)
            for ws in dead:
                self.disconnect(user_id, ws)

    async def broadcast(self, event: str, data: dict | None = None):
        """Broadcast to all connected users."""
        payload = json.dumps({"event": event, "data": data or {}})
        dead = []
        for user_id, connections in list(self._connections.items()):
            for ws in connections:
                try:
                    await ws.send_text(payload)
                except Exception:
                    dead.append((user_id, ws))
        for user_id, ws in dead:
            self.disconnect(user_id, ws)

    @property
    def connected_count(self) -> int:
        return sum(len(v) for v in self._connections.values())

    @property
    def active_users(self) -> list[int]:
        return list(self._connections.keys())


ws_manager = WSConnectionManager()
