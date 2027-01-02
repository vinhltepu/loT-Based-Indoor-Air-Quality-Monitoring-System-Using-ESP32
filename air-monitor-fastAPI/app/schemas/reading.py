from datetime import datetime
from pydantic import BaseModel, ConfigDict, Field


class ReadingCreate(BaseModel):
    temperature: float = Field(ge=-40, le=80)
    humidity: float = Field(ge=0, le=100)
    gas: int = Field(ge=0, le=4095)


class ReadingOut(ReadingCreate):
    model_config = ConfigDict(from_attributes=True)

    id: int
    created_at: datetime