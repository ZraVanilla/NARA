import json
import asyncio
from typing import Callable, Awaitable
from datetime import datetime, timezone

import paho.mqtt.client as mqtt
from app.core.config import settings
from app.core.logging import get_logger

logger = get_logger(__name__)

TopicHandler = Callable[[str, dict], Awaitable[None]]


class MQTTService:
    MQTT_TOPIC_PREFIX = "nara"

    def __init__(self):
        self.client: mqtt.Client | None = None
        self._handlers: dict[str, TopicHandler] = {}
        self._loop: asyncio.AbstractEventLoop | None = None

    def _build_topic(self, subtopic: str) -> str:
        return f"{self.MQTT_TOPIC_PREFIX}/{subtopic}"

    def register_handler(self, subtopic: str, handler: TopicHandler):
        self._handlers[subtopic] = handler
        logger.info(f"MQTT handler registered: {subtopic}")

    def _on_connect(self, client, userdata, flags, reason_code, properties):
        if reason_code == 0:
            logger.info("MQTT connected to broker")
            # Subscribe to device inbound topics
            client.subscribe(self._build_topic("device/+/status"))
            client.subscribe(self._build_topic("device/+/response"))
            client.subscribe(self._build_topic("device/+/pair"))
            client.subscribe(self._build_topic("device/+/sensor"))
            client.subscribe(self._build_topic("device/+/voice"))
            client.subscribe(self._build_topic("device/+/voice_start"))
            client.subscribe(self._build_topic("device/+/voice_end"))
        else:
            logger.error("MQTT connection failed", rc=str(reason_code))

    def _on_message(self, client, userdata, msg):
        try:
            payload = json.loads(msg.payload.decode()) if msg.payload else {}
        except json.JSONDecodeError:
            payload = {"raw": msg.payload.decode(errors="replace")}

        topic = msg.topic
        logger.debug("MQTT message received", topic=topic)

        # NARA topic pattern: nara/device/{device_id}/{action}[/...]
        parts = topic.split("/")
        if len(parts) >= 4 and parts[0] == self.MQTT_TOPIC_PREFIX and parts[1] == "device":
            device_id = parts[2]
            action = parts[3]

            # Try multi-segment handlers first (e.g. "device/voice_start")
            for end_idx in range(len(parts) - 1, 3, -1):
                handler_key = "/".join(parts[3:end_idx + 1])
                if handler_key in self._handlers:
                    self._schedule_handler(handler_key, device_id, payload)
                    return

            # Fallback to single-segment (e.g. "device/status")
            handler_key = f"device/{action}"
            if handler_key in self._handlers:
                self._schedule_handler(handler_key, device_id, payload)

    def _schedule_handler(self, handler_key: str, device_id: str, payload: dict):
        if self._loop is None or self._loop.is_closed():
            logger.error("MQTT event loop unavailable", handler=handler_key)
            return
        future = asyncio.run_coroutine_threadsafe(
            self._handlers[handler_key](device_id, payload), self._loop
        )
        future.add_done_callback(self._log_handler_error)

    @staticmethod
    def _log_handler_error(future):
        try:
            future.result()
        except Exception:
            logger.exception("MQTT handler failed")

    def _on_disconnect(self, client, userdata, disconnect_flags, reason_code, properties):
        if reason_code != 0:
            logger.warning("MQTT unexpected disconnect", rc=str(reason_code))

    async def connect(self):
        self._loop = asyncio.get_running_loop()
        broker_host = settings.MQTT_HOST
        broker_port = settings.MQTT_PORT

        self.client = mqtt.Client(
            mqtt.CallbackAPIVersion.VERSION2,
            client_id="nara-server",
        )
        self.client.on_connect = self._on_connect
        self.client.on_message = self._on_message
        self.client.on_disconnect = self._on_disconnect

        if settings.MQTT_USERNAME and settings.MQTT_PASSWORD:
            self.client.username_pw_set(settings.MQTT_USERNAME, settings.MQTT_PASSWORD)

        if settings.MQTT_TLS:
            self.client.tls_set()
            logger.info("MQTT TLS enabled")

        self.client.connect_async(broker_host, broker_port, keepalive=60)
        self.client.loop_start()

        # Wait for connection
        for _ in range(10):
            if self.client.is_connected():
                break
            await asyncio.sleep(0.5)
        else:
            logger.warning(
                "MQTT connection timeout — API is running without device messaging"
            )

    async def disconnect(self):
        if self.client:
            self.client.loop_stop()
            self.client.disconnect()
            logger.info("MQTT disconnected")

    async def publish(
        self,
        device_id: str,
        command: str,
        payload: dict | None = None,
        command_id: int | None = None,
    ):
        if not self.client or not self.client.is_connected():
            logger.error(
                "MQTT not connected, cannot publish",
                device_id=device_id,
                command=command,
            )
            return False

        topic = self._build_topic(f"device/{device_id}/command")
        msg = {"command": command, "timestamp": datetime.now(timezone.utc).isoformat()}
        if command_id is not None:
            msg["command_id"] = command_id
        if payload:
            msg["payload"] = payload

        result = self.client.publish(topic, json.dumps(msg), qos=1)
        logger.info("MQTT publish", topic=topic, command=command, mid=result.mid)
        return result.rc == mqtt.MQTT_ERR_SUCCESS

    @property
    def connected(self) -> bool:
        return self.client is not None and self.client.is_connected()


mqtt_service = MQTTService()
