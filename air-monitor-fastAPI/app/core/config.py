from pydantic_settings import BaseSettings


class Settings(BaseSettings):
    PROJECT_NAME: str = "Giám sát chất lượng không khí"
    SQLALCHEMY_DATABASE_URI: str = "sqlite:///./air.db"


settings = Settings()