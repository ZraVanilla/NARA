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
    SPEAK = "speak"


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
    expires_in_seconds: int = 300


class PairingStart(BaseModel):
    device_id: str = Field(..., min_length=4, max_length=64)


class PairingConfirm(BaseModel):
    pairing_code: str = Field(..., pattern=r"^\d{6}$")


class LinkByCodeRequest(BaseModel):
    code: str = Field(..., pattern=r"^\d{6}$")


class DeviceRequestCode(BaseModel):
    device_id: str = Field(..., min_length=4, max_length=64)


class DeviceCodeResponse(BaseModel):
    device_id: str
    code: str
    expires_in_seconds: int = 600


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


class DeviceBootstrapRequest(BaseModel):
    device_id: str = Field(..., min_length=4, max_length=64)
    firmware_version: Optional[str] = Field(default=None, max_length=32)
    mac_address: Optional[str] = Field(default=None, max_length=32)


class DeviceBootstrapFirmware(BaseModel):
    version: str
    url: str = ""
    update_available: bool = False


class DeviceBootstrapUser(BaseModel):
    name: str
    education_level: str = ""
    grade: Optional[int] = None
    xp: int = 0
    streak_days: int = 1


class DeviceBootstrapResponse(BaseModel):
    device_id: str
    api_url: str
    mqtt_uri: str
    mqtt_username: str = ""
    mqtt_password: str = ""
    device_token: Optional[str] = None
    paired: bool = False
    pairing_code: Optional[str] = None
    mode: str = "learning"
    user: Optional[DeviceBootstrapUser] = None
    firmware: DeviceBootstrapFirmware
