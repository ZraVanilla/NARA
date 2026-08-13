import logging
import sys

from app.core.config import settings


class NARALogger(logging.LoggerAdapter):
    """Logger adapter that supports keyword arguments as structured context."""

    def __init__(self, name):
        logger = logging.getLogger(name)
        super().__init__(logger, {})

    def _process(self, msg, kwargs):
        # Preserve standard logging kwargs
        std = {}
        for key in ("exc_info", "stack_info", "stacklevel"):
            if key in kwargs:
                std[key] = kwargs.pop(key)
        extra = kwargs.pop("extra", {})
        if kwargs:
            ctx = " ".join(f"{k}={v}" for k, v in kwargs.items())
            msg = f"{msg} [{ctx}]"
            kwargs.clear()
        std["extra"] = extra
        return msg, std

    def debug(self, msg, *args, **kwargs):
        msg, kw = self._process(msg, kwargs)
        self.logger.debug(msg, *args, **kw)

    def info(self, msg, *args, **kwargs):
        msg, kw = self._process(msg, kwargs)
        self.logger.info(msg, *args, **kw)

    def warning(self, msg, *args, **kwargs):
        msg, kw = self._process(msg, kwargs)
        self.logger.warning(msg, *args, **kw)

    def error(self, msg, *args, **kwargs):
        msg, kw = self._process(msg, kwargs)
        self.logger.error(msg, *args, **kw)

    def exception(self, msg, *args, **kwargs):
        msg, kw = self._process(msg, kwargs)
        self.logger.exception(msg, *args, **kw)


def get_logger(name: str) -> NARALogger:
    """Get a structured logger that supports keyword arguments."""
    return NARALogger(name)


def setup_logging():
    level = logging.DEBUG if settings.APP_ENV == "development" else logging.INFO

    formatter = logging.Formatter(
        "%(asctime)s [%(levelname)s] %(name)s: %(message)s",
        datefmt="%Y-%m-%d %H:%M:%S",
    )

    handler = logging.StreamHandler(sys.stdout)
    handler.setFormatter(formatter)

    root_logger = logging.getLogger()
    root_logger.setLevel(level)
    root_logger.handlers.clear()
    root_logger.addHandler(handler)

    # Quiet noisy third-party loggers
    logging.getLogger("sqlalchemy.engine").setLevel(logging.WARNING)
    logging.getLogger("aiosqlite").setLevel(logging.WARNING)
