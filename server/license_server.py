#!/usr/bin/env python3
"""FKGames Pack Studio local license server (development only).
Runs on localhost. Not a production deployment.
Requires: pip install fastapi uvicorn sqlalchemy
"""
import os
import hashlib
import hmac
import time
from datetime import datetime, timedelta
from fastapi import FastAPI, HTTPException, Depends
from fastapi.security import HTTPBearer
from pydantic import BaseModel
from sqlalchemy import create_engine, Column, Integer, String, DateTime, Boolean
from sqlalchemy.orm import sessionmaker, declarative_base

DB = os.environ.get("FKGAMES_LICENSE_DB", "sqlite:///./licenses.db")
engine = create_engine(DB)
Session = sessionmaker(bind=engine)
Base = declarative_base()
app = FastAPI(title="FKGames License Server (local)")
security = HTTPBearer()

class License(Base):
    __tablename__ = "licenses"
    id = Column(Integer, primary_key=True)
    key = Column(String, unique=True, index=True)
    type = Column(String)  # 3d, 1w, 1m, unlimited
    expires_at = Column(DateTime, nullable=True)
    revoked = Column(Boolean, default=False)
    max_devices = Column(Integer, default=2)

class Device(Base):
    __tablename__ = "devices"
    id = Column(Integer, primary_key=True)
    license_key = Column(String, index=True)
    device_id = Column(String)
    last_seen = Column(DateTime)
    transferred_at = Column(DateTime, nullable=True)

Base.metadata.create_all(engine)

class ActivateRequest(BaseModel):
    key: str
    device_id: str

@app.post("/activate")
def activate(req: ActivateRequest):
    s = Session()
    lic = s.query(License).filter_by(key=req.key).first()
    if not lic or lic.revoked:
        raise HTTPException(403, "invalid or revoked")
    if lic.expires_at and lic.expires_at < datetime.utcnow():
        raise HTTPException(403, "expired")
    devices = s.query(Device).filter_by(license_key=req.key).all()
    if len(devices) >= lic.max_devices and not any(d.device_id == req.device_id for d in devices):
        raise HTTPException(403, "device limit")
    # transfer check: 30 days
    existing = next((d for d in devices if d.device_id == req.device_id), None)
    if not existing and devices:
        last = max(d.transferred_at or d.last_seen for d in devices)
        if (datetime.utcnow() - last).days < 30:
            raise HTTPException(403, "transfer cooldown")
    if not existing:
        s.add(Device(license_key=req.key, device_id=req.device_id, last_seen=datetime.utcnow()))
    else:
        existing.last_seen = datetime.utcnow()
    s.commit()
    return {"ok": True, "type": lic.type, "expires_at": lic.expires_at.isoformat() if lic.expires_at else None}

@app.post("/verify")
def verify(req: ActivateRequest):
    return activate(req)

@app.post("/admin/create")
def admin_create(key: str, type: str = "1m", days: int = 30):
    # In production this would require admin auth
    s = Session()
    exp = None if type == "unlimited" else datetime.utcnow() + timedelta(days=days)
    lic = License(key=key, type=type, expires_at=exp)
    s.add(lic)
    s.commit()
    return {"ok": True, "key": key}

if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="127.0.0.1", port=8443)
