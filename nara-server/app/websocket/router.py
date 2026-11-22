from fastapi import APIRouter, WebSocket, WebSocketDisconnect, Query
from sqlalchemy import select
from app.core.security import decode_access_token
from app.core.database import AsyncSessionLocal
from app.auth.models import User
from app.auth.sessions import is_session_active
from app.devices.models import Device, DevicePairing
from app.websocket.manager import ws_manager
from app.core.logging import get_logger

logger = get_logger(__name__)

router = APIRouter()


async def _authenticate(token: str) -> tuple[int, User | None]:
    payload = decode_access_token(token)
    if payload is None or not isinstance(payload.get("sub"), str):
        return 0, None
    try:
        user_id = int(payload["sub"])
    except (TypeError, ValueError):
        return 0, None
    session_id = payload.get("sid")
    generation = payload.get("auth_generation")
    if not isinstance(session_id, str) or not isinstance(generation, int):
        return 0, None
    if not await is_session_active(user_id, session_id):
        return 0, None
    async with AsyncSessionLocal() as session:
        user = (await session.execute(select(User).where(User.id == user_id, User.is_active == True))).scalar_one_or_none()
    return user_id, user


async def _owns_device(user_id: int, device_id: str) -> bool:
    async with AsyncSessionLocal() as session:
        result = await session.execute(
            select(Device.id)
            .join(DevicePairing, DevicePairing.device_id == Device.id)
            .where(
                Device.device_id == device_id,
                DevicePairing.user_id == user_id,
                DevicePairing.is_active == True,
            )
        )
        return result.scalar_one_or_none() is not None


@router.websocket("/ws")
async def websocket_endpoint(
    websocket: WebSocket,
    token: str = Query(...),
):
    """Main WebSocket endpoint — JWT authenticated."""
    user_id, user = await _authenticate(token)
    if user is None:
        await websocket.close(code=4001, reason="Invalid or expired token")
        return
    await ws_manager.connect(user_id, websocket)

    try:
        while True:
            data = await websocket.receive_text()
            if data == "ping":
                await websocket.send_text('{"event":"pong"}')
    except WebSocketDisconnect:
        ws_manager.disconnect(user_id, websocket)
    except Exception as e:
        logger.error("WebSocket error", user_id=user_id, error=str(e))
        ws_manager.disconnect(user_id, websocket)


@router.websocket("/ws/device/{device_id}")
async def device_websocket(
    websocket: WebSocket,
    device_id: str,
    token: str = Query(...),
):
    """Device-dedicated WebSocket — subscribe to single device events."""
    user_id, user = await _authenticate(token)
    if user is None or not await _owns_device(user_id, device_id):
        await websocket.close(code=4001, reason="Invalid or expired token")
        return
    await ws_manager.connect(user_id, websocket)
    await ws_manager.send_to_user(user_id, "subscribed", {"device_id": device_id})

    try:
        while True:
            data = await websocket.receive_text()
            if data == "ping":
                await websocket.send_text('{"event":"pong"}')
    except WebSocketDisconnect:
        ws_manager.disconnect(user_id, websocket)
    except Exception as e:
        logger.error("Device WS error", device_id=device_id, error=str(e))
        ws_manager.disconnect(user_id, websocket)
