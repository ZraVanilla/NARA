import enum
from datetime import datetime
from pydantic import BaseModel, Field
from typing import Optional


class DeviceCommandType(str, enum.Enum):
    SET_MODE = "set_mode"
    REBOOT = "reboot"
    UPDATE_FIRMWARE = "update_firmware"
    PLAY_AUDIO = "play_audio"
    SHOW_TEXT = "show_text"
    GET_STATUS = "get_status"
    GET_SENSOR = "get_sensor"
    START_RECORDING = "start_recording"
    STOP_RECORDING = "stop_recording"


class DeviceCreate(BaseModel):
    device_id: str = Field(..., min_length=4, max_length=64)
    name: str = Field(..., min_length=1, max_length=128)
    firmware_version: Optional[str] = None


class DeviceUpdate(BaseModel):
    name: Optional[str] = None
    mode: Optional[str] = None
    is_active: Optional[bool] = None


class DeviceResponse(BaseModel):
    id: int
    device_id: str
    name: str
    status: str
    mode: str
    firmware_version: Optional[str] = None
    ip_address: Optional[str] = None
    last_seen: Optional[datetime] = None
    is_active: bool
    is_paired: bool = False
    created_at: datetime


class DeviceListResponse(BaseModel):
    total: int
    items: list[DeviceResponse]


class PairingResponse(BaseModel):
    device_id: int
    pairing_code: str
    expires_in_seconds: int = 300


class PairingConfirm(BaseModel):
    pairing_code: str


class DeviceCommandRequest(BaseModel):
    command: DeviceCommandType
    payload: Optional[dict] = None


class DeviceCommandResponse(BaseModel):
    id: int
    device_id: int
    command: str
    payload: Optional[dict] = None
    status: str
    response: Optional[dict] = None
    created_at: datetime
    completed_at: Optional[datetime] = None


class DeviceSensorData(BaseModel):
    device_id: str
    temperature: Optional[float] = None
    humidity: Optional[float] = None
    light_level: Optional[float] = None
    battery_level: Optional[int] = None
    timestamp: datetime
