from pydantic import BaseModel, ConfigDict, Field

class ThresholdSchema(BaseModel):
    model_config = ConfigDict(from_attributes=True)

    temp_max: float = Field(ge=-40, le=80)
    humidity_max: float = Field(ge=0, le=100)
    gas_max: int = Field(ge=0, le=4095)