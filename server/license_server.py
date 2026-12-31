#!/usr/bin/env python3
"""FKGames License Server (local development).
Not a production deployment. Requires domain/VPS for production.
Run: pip install fastapi uvicorn sqlalchemy passlib[bcrypt] python-jose
     uvicorn license_server:app --host 127.0.0.1 --port 8443
"""
import os, secrets, hashlib
from datetime import datetime, timedelta
from fastapi import FastAPI, HTTPException, Depends, Header
from pydantic import BaseModel
from sqlalchemy import create_engine, Column, Integer, String, DateTime, Boolean
from sqlalchemy.orm import sessionmaker, declarative_base

DB = os.environ.get("FKGAMES_LICENSE_DB", "sqlite:///./licenses.db")
engine = create_engine(DB)
Session = sessionmaker(bind=engine)
Base = declarative_base()
app = FastAPI(title="FKGames License Server (local)")

class User(Base):
    __tablename__ = "users"
    id = Column(Integer, primary_key=True)
    username = Column(String, unique=True)
    password_hash = Column(String)
    role = Column(String)  # "admin" or "customer"

class License(Base):
    __tablename__ = "licenses"
    id = Column(Integer, primary_key=True)
    key = Column(String, unique=True)
    owner = Column(String)
    type = Column(String)
    expires_at = Column(DateTime, nullable=True)
    revoked = Column(Boolean, default=False)
    max_devices = Column(Integer, default=2)

class Device(Base):
    __tablename__ = "devices"
    id = Column(Integer, primary_key=True)
    license_key = Column(String)
    device_id = Column(String)
    last_seen = Column(DateTime)

Base.metadata.create_all(engine)

def hash_pw(pw: str) -> str:
    return hashlib.sha256(pw.encode()).hexdigest()

def get_user(token: str = Header(None)):
    if not token:
        raise HTTPException(401, "missing token")
    s = Session()
    u = s.query(User).filter_by(username=token).first()  # simplified token=username for local
    if not u:
        raise HTTPException(401, "invalid token")
    return u

class LoginReq(BaseModel):
    username: str
    password: str

@app.post("/login")
def login(req: LoginReq):
    s = Session()
    u = s.query(User).filter_by(username=req.username).first()
    if not u or u.password_hash != hash_pw(req.password):
        raise HTTPException(401, "bad credentials")
    return {"token": u.username, "role": u.role}

@app.post("/admin/create-customer")
def create_customer(username: str, password: str, user=Depends(get_user)):
    if user.role != "admin":
        raise HTTPException(403, "admin only")
    s = Session()
    if s.query(User).filter_by(username=username).first():
        raise HTTPException(400, "exists")
    s.add(User(username=username, password_hash=hash_pw(password), role="customer"))
    s.commit()
    return {"ok": True}

@app.post("/admin/create-license")
def create_license(owner: str, type: str = "1m", days: int = 30, user=Depends(get_user)):
    if user.role != "admin":
        raise HTTPException(403, "admin only")
    key = "FK-" + secrets.token_hex(8).upper()
    exp = None if type == "unlimited" else datetime.utcnow() + timedelta(days=days)
    s = Session()
    s.add(License(key=key, owner=owner, type=type, expires_at=exp))
    s.commit()
    return {"key": key, "owner": owner}

@app.get("/me/license")
def my_license(user=Depends(get_user)):
    s = Session()
    lic = s.query(License).filter_by(owner=user.username).first()
    if not lic:
        return {"license": None}
    return {"key": lic.key, "type": lic.type, "expires_at": lic.expires_at.isoformat() if lic.expires_at else None, "revoked": lic.revoked}

@app.post("/activate")
def activate(key: str, device_id: str, user=Depends(get_user)):
    s = Session()
    lic = s.query(License).filter_by(key=key).first()
    if not lic or lic.revoked or lic.owner != user.username:
        raise HTTPException(403, "invalid")
    if lic.expires_at and lic.expires_at < datetime.utcnow():
        raise HTTPException(403, "expired")
    devices = s.query(Device).filter_by(license_key=key).all()
    if len(devices) >= lic.max_devices and not any(d.device_id == device_id for d in devices):
        raise HTTPException(403, "device limit")
    if not any(d.device_id == device_id for d in devices):
        s.add(Device(license_key=key, device_id=device_id, last_seen=datetime.utcnow()))
    s.commit()
    return {"ok": True}

# Seed admin on first run
@app.post("/admin/revoke")
def revoke(key: str, user=Depends(get_user)):
    if user.role != "admin":
        raise HTTPException(403, "admin only")
    s = Session()
    lic = s.query(License).filter_by(key=key).first()
    if not lic:
        raise HTTPException(404, "not found")
    lic.revoked = True
    s.commit()
    return {"ok": True}

@app.post("/admin/extend")
def extend(key: str, days: int, user=Depends(get_user)):
    if user.role != "admin":
        raise HTTPException(403, "admin only")
    s = Session()
    lic = s.query(License).filter_by(key=key).first()
    if not lic or not lic.expires_at:
        raise HTTPException(400, "cannot extend")
    lic.expires_at = lic.expires_at + timedelta(days=days)
    s.commit()
    return {"ok": True, "expires_at": lic.expires_at.isoformat()}

@app.post("/admin/reset-devices")
def reset_devices(key: str, user=Depends(get_user)):
    if user.role != "admin":
        raise HTTPException(403, "admin only")
    s = Session()
    s.query(Device).filter_by(license_key=key).delete()
    s.commit()
    return {"ok": True}

@app.on_event("startup")
def seed():
    s = Session()
    if not s.query(User).filter_by(username="admin").first():
        s.add(User(username="admin", password_hash=hash_pw("admin123"), role="admin"))
        s.commit()

if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="127.0.0.1", port=8443)
