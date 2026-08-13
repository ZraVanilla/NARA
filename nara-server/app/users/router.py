from fastapi import APIRouter, Depends, HTTPException, status, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.database import get_session
from app.core.security import hash_password
from app.auth.models import User
from app.auth.dependencies import get_admin_user
from app.users.schemas import UserCreate, UserUpdate, UserDetail, UserListResponse

router = APIRouter(prefix="/api/v1/users", tags=["users"])


@router.get("", response_model=UserListResponse)
async def list_users(
    page: int = Query(1, ge=1),
    page_size: int = Query(20, ge=1, le=100),
    role: str | None = Query(None),
    search: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
    _admin: User = Depends(get_admin_user),
):
    base_query = select(User)
    count_query = select(func.count(User.id))

    if role:
        base_query = base_query.where(User.role == role)
        count_query = count_query.where(User.role == role)

    if search:
        search_filter = User.name.ilike(f"%{search}%") | User.email.ilike(f"%{search}%")
        base_query = base_query.where(search_filter)
        count_query = count_query.where(search_filter)

    total_result = await session.execute(count_query)
    total = total_result.scalar()

    offset = (page - 1) * page_size
    result = await session.execute(
        base_query.order_by(User.created_at.desc()).offset(offset).limit(page_size)
    )
    users = result.scalars().all()

    return UserListResponse(
        total=total,
        page=page,
        page_size=page_size,
        items=[UserDetail.model_validate(u) for u in users],
    )


@router.post("", response_model=UserDetail, status_code=status.HTTP_201_CREATED)
async def create_user(
    data: UserCreate,
    session: AsyncSession = Depends(get_session),
    _admin: User = Depends(get_admin_user),
):
    exists = await session.execute(select(User).where(User.email == data.email))
    if exists.scalar_one_or_none():
        raise HTTPException(status_code=400, detail="Email already registered")

    user = User(
        name=data.name,
        email=data.email,
        password_hash=hash_password(data.password),
        role=data.role,
        education_level=data.education_level,
        grade=data.grade,
    )
    session.add(user)
    await session.flush()
    await session.refresh(user)
    return UserDetail.model_validate(user)


@router.get("/{user_id}", response_model=UserDetail)
async def get_user(
    user_id: int,
    session: AsyncSession = Depends(get_session),
    _admin: User = Depends(get_admin_user),
):
    result = await session.execute(select(User).where(User.id == user_id))
    user = result.scalar_one_or_none()
    if not user:
        raise HTTPException(status_code=404, detail="User not found")
    return UserDetail.model_validate(user)


@router.patch("/{user_id}", response_model=UserDetail)
async def update_user(
    user_id: int,
    data: UserUpdate,
    session: AsyncSession = Depends(get_session),
    _admin: User = Depends(get_admin_user),
):
    result = await session.execute(select(User).where(User.id == user_id))
    user = result.scalar_one_or_none()
    if not user:
        raise HTTPException(status_code=404, detail="User not found")

    if data.name is not None:
        user.name = data.name
    if data.email is not None:
        existing = await session.execute(
            select(User).where(User.email == data.email, User.id != user_id)
        )
        if existing.scalar_one_or_none():
            raise HTTPException(status_code=400, detail="Email already in use")
        user.email = data.email
    if data.role is not None:
        user.role = data.role
    if data.education_level is not None:
        user.education_level = data.education_level
    if data.grade is not None:
        user.grade = data.grade
    if data.is_active is not None:
        user.is_active = data.is_active

    session.add(user)
    await session.flush()
    await session.refresh(user)
    return UserDetail.model_validate(user)


@router.delete("/{user_id}", status_code=status.HTTP_204_NO_CONTENT)
async def delete_user(
    user_id: int,
    session: AsyncSession = Depends(get_session),
    _admin: User = Depends(get_admin_user),
):
    result = await session.execute(select(User).where(User.id == user_id))
    user = result.scalar_one_or_none()
    if not user:
        raise HTTPException(status_code=404, detail="User not found")

    # Soft delete: deactivate
    user.is_active = False
    session.add(user)
    await session.flush()
