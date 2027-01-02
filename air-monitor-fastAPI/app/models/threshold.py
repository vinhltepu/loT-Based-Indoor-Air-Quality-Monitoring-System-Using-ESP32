from sqlalchemy import Column, Float, Integer
from app.db.base import Base


class Threshold(Base):
    __tablename__ = "thresholds"

    id           = Column(Integer, primary_key=True)
    temp_max     = Column(Float, nullable=False, default=35)
    humidity_max = Column(Float, nullable=False, default=80)
    gas_max      = Column(Integer, nullable=False, default=2000)