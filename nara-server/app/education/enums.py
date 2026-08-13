import enum


class EducationLevel(str, enum.Enum):
    SD_5 = "SD-5"
    SD_6 = "SD-6"
    SMP_7 = "SMP-7"
    SMP_8 = "SMP-8"
    SMP_9 = "SMP-9"
    SMA_10 = "SMA-10"
    SMA_11 = "SMA-11"
    SMA_12 = "SMA-12"
    SMK_10 = "SMK-10"
    SMK_11 = "SMK-11"
    SMK_12 = "SMK-12"


class Mode(str, enum.Enum):
    VOICE_AI = "voice_ai"
    BELAJAR = "belajar"
    LATIHAN = "latihan"
    CODING_LAB = "coding_lab"


class Subject(str, enum.Enum):
    MATEMATIKA = "matematika"
    IPA = "ipa"
    IPS = "ips"
    BAHASA_INDONESIA = "bahasa_indonesia"
    BAHASA_INGGRIS = "bahasa_inggris"
    PKN = "pkn"
    INFORMATIKA = "informatika"
    SENI = "seni"
