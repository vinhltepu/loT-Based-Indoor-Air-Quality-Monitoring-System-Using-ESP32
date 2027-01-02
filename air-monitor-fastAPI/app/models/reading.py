from datetime import datetime
from sqlalchemy import Column, DateTime, Float, Integer
from app.db.base import Base

class Reading(Base):
    __tablename__ = "readings"

    id          = Column(Integer, primary_key=True, index=True)
    temperature = Column(Float, nullable=False)    
    humidity    = Column(Float, nullable=False)    
    gas         = Column(Integer, nullable=False)  
    created_at  = Column(DateTime, default=datetime.now, nullable=False, index=True)