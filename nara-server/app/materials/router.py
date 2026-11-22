from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.ext.asyncio import AsyncSession
from sqlalchemy import select, func

from app.core.database import get_session
from app.education.models import Material
from app.auth.dependencies import get_current_user_dependency
from app.auth.models import User
from app.materials.schemas import MaterialItem, MaterialDetail, MaterialListResponse

router = APIRouter(prefix="/api/v1/materials", tags=["materials"])


@router.get("", response_model=MaterialListResponse)
async def list_materials(
    page: int = Query(1, ge=1),
    page_size: int = Query(20, ge=1, le=100),
    subject: str | None = Query(None),
    education_level: str | None = Query(None),
    grade: int | None = Query(None),
    mode: str | None = Query(None),
    search: str | None = Query(None),
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    base = select(Material).where(Material.is_active == True)
    count = select(func.count(Material.id)).where(Material.is_active == True)

    if subject:
        base = base.where(Material.subject == subject)
        count = count.where(Material.subject == subject)
    if education_level:
        level_filter = (
            (Material.education_level == education_level)
            | Material.education_level.ilike(f"{education_level}-%")
        )
        base = base.where(level_filter)
        count = count.where(level_filter)
    if grade:
        base = base.where(Material.grade == grade)
        count = count.where(Material.grade == grade)
    if mode:
        base = base.where(Material.mode == mode)
        count = count.where(Material.mode == mode)
    if search:
        search_filter = Material.title.ilike(f"%{search}%") | Material.keywords.ilike(f"%{search}%")
        base = base.where(search_filter)
        count = count.where(search_filter)

    total = (await session.execute(count)).scalar()
    offset = (page - 1) * page_size
    rows = (await session.execute(
        base.order_by(Material.education_level, Material.grade, Material.order)
        .offset(offset).limit(page_size)
    )).scalars().all()

    return MaterialListResponse(
        total=total,
        page=page,
        page_size=page_size,
        items=[MaterialItem.model_validate(m) for m in rows],
    )


@router.get("/by-level")
async def materials_by_level(
    education_level: str = Query(..., description="e.g. SD-5, SMP-7, SMA-10"),
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    """Get all materials grouped by order for a specific level."""
    rows = (await session.execute(
        select(Material)
        .where(Material.education_level == education_level, Material.is_active == True)
        .order_by(Material.order)
    )).scalars().all()

    return {
        "education_level": education_level,
        "total": len(rows),
        "materials": [MaterialItem.model_validate(m) for m in rows],
    }


@router.get("/subjects")
async def get_subjects(
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    rows = (await session.execute(
        select(Material.subject).where(Material.is_active == True).distinct()
    )).scalars().all()
    return {"subjects": sorted(rows)}


@router.get("/{material_id}", response_model=MaterialDetail)
async def get_material(
    material_id: int,
    session: AsyncSession = Depends(get_session),
    _user: User = Depends(get_current_user_dependency),
):
    result = await session.execute(
        select(Material).where(Material.id == material_id, Material.is_active == True)
    )
    material = result.scalar_one_or_none()
    if not material:
        raise HTTPException(status_code=404, detail="Material not found")
    return MaterialDetail.model_validate(material)
