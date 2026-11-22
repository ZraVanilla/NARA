from functools import lru_cache

from pydantic_settings import BaseSettings


class Settings(BaseSettings):
    APP_NAME: str = "NARA"
    APP_ENV: str = "development"
    APP_HOST: str = "0.0.0.0"
    APP_PORT: int = 8000

    DATABASE_URL: str = "postgresql+asyncpg://nara:nara_password@postgres:5432/nara"
    DATABASE_URL_SYNC: str = "postgresql+psycopg2://nara:nara_password@postgres:5432/nara"

    REDIS_URL: str = "redis://redis:6379/0"

    JWT_SECRET: str = "change-me"
    JWT_ALGORITHM: str = "HS256"
    JWT_EXPIRE_MINUTES: int = 60

    AI_PROVIDER: str = "openai"
    AI_API_KEY: str = ""
    AI_BASE_URL: str = ""
    AI_MODEL: str = "gpt-4o-mini"
    AI_VISION_MODEL: str = ""
    AI_FALLBACK_PROVIDER: str = ""
    AI_FALLBACK_API_KEY: str = ""
    AI_FALLBACK_BASE_URL: str = ""
    AI_FALLBACK_MODEL: str = ""
    AI_FALLBACK2_PROVIDER: str = ""
    AI_FALLBACK2_API_KEY: str = ""
    AI_FALLBACK2_BASE_URL: str = ""
    AI_FALLBACK2_MODELS: str = ""
    STT_MODEL: str = "whisper-1"
    TTS_MODEL: str = "tts-1"
    ELEVENLABS_API_KEY: str = ""


    MQTT_HOST: str = "hivemq"
    MQTT_PORT: int = 1883
    MQTT_WS_PORT: int = 0
    MQTT_TLS: bool = False
    MQTT_USERNAME: str = ""
    MQTT_PASSWORD: str = ""
    PUBLIC_MQTT_URI: str = ""

    LATEST_FIRMWARE_VERSION: str = "0.1.0"
    LATEST_FIRMWARE_URL: str = ""

    PUBLIC_API_URL: str = ""
    WEBSITE_URL: str = "http://localhost:5500"
    CORS_ORIGINS: str = "http://localhost:5500,http://127.0.0.1:5500"
    GOOGLE_CLIENT_ID: str = ""
    DEVICE_AUTH_TOKENS: str = "{}"

    CODING_LAB_EXECUTION_ENABLED: bool = False
    AUTO_CREATE_SCHEMA: bool = False

    model_config = {"env_file": ".env", "case_sensitive": True}


@lru_cache()
def get_settings() -> Settings:
    return Settings()


settings = get_settings()
