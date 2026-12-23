# [FEAT] 시연 반영분(해킹 4칸·해킹 거리·컷신 30초·Map2 콜리전·그래픽 설정) + 용량 정리

- 브랜치: `feat/lkj-enemy-hack-4arrows` → `develop`

## 개요 (Overview)

GGC 전시·수업 발표 때 고친 내용과 시연 뒤 용량 정리를 한 브랜치에 모았습니다. 커밋은 작업별로 나눠 두었습니다(12개).

## 관련 이슈 (Related Issues)

---

## 변경 사항 (Changes)

- **여동생 적 해킹:** 화살표 퍼즐 5칸 → 4칸(`SisterHackComponent.h`, 해킹 기획 문서)
- **제미니 "해킹":** 근처(적 해킹과 같은 거리 `EnemySearchRange`) 단말기만 대상. 없으면 "근처에 해킹할 만한 대상이 없어요." 서버로 보내는 `terminal_locked_count`도 근처 기준
- **오프닝 컷신:** 40초 → 30초(컷 길이·자막 시간 조정)
- **Map2 콜리전:** 계단 봉인 콜리전 제거, 덕트 천장 콜리전을 덕트 크기에 맞춤, 차양 투명벽 제거(해당 액터만 수정)
- **그래픽 설정:** 설정창에 DISPLAY / GRAPHICS 탭 추가(탭 6개). 해상도·창 모드는 APPLY 후 15초 확인(KEEP/REVERT), 프레임 제한·VSync, 프리셋 3종 + 렌더 스케일·텍스처·그림자·조명. 첫 실행 때 전용 VRAM으로 프리셋 자동 선택. 신규 `UCXGraphicsSubsystem`, 콘솔 `CXGfxState/Preset/FakeVram/AutoDetect`, `Build.cs`에 `RHI` 추가
- **레이트레이싱 끄기:** `r.RayTracing`, `RayTracingProxies.ProjectEnabled` = False, 쿠킹 목록에서 `NNEDenoiser` 제외
- **시연용 설정(되돌리지 않음):** `DefaultGame.ini` 제미니 서버를 로컬(`127.0.0.1:8000`, 토큰 빈 값)로, 맵 이동 시 배터리 +100
- **용량 정리:** `Docs/Screenshots` 삭제, `Art/Source`의 원본 FBX·`.fbm` 삭제, 미사용 맵 삭제(스크래치·리디렉터 맵, `Map3_work`·`stage2_KJM`, SoulCity 데모 맵). 남은 맵은 Title / Map1 / Map2 / SaveCorridor

---

## 스크린샷 / 영상 (Screenshots / Video)

없음

---

## 테스트 방법 (How to Test)

1. 에디터 타깃 전체 빌드
2. 게임 실행 → 설정 → DISPLAY / GRAPHICS 탭에서 값 변경, `CXGfxState`로 적용값 확인
3. Map1·Map2를 처음부터 플레이(해킹 4칸, 제미니 "해킹", Map2 계단·덕트·차양)

**예상 결과:**
빌드 성공, 남은 맵 4개가 문제없이 열리고 이동됨.

---

## 리뷰 포인트 (Review Focus)

- 빌드와 콘솔 명령(`CXGfx*`)은 확인했지만, **삭제 커밋 이후 에디터 열기·패키징은 아직 안 해 봤습니다.** 지운 맵은 쿠킹되는 맵 4개에서 참조하지 않는 것만 확인했습니다
- 그래픽 설정 UI(6탭 폭, 게임패드 조작, 패키지에서 해상도 전환)는 화면 확인 전입니다
- Epic 샘플 콘텐츠(ThirdPerson, Variant_*, LevelPrototyping, Characters)는 우리 콘텐츠가 참조해서 지우지 않았습니다
- 지운 스크린샷·FBX를 가리키는 문서 링크가 일부 깨집니다(수정 안 함). 과거 커밋에는 남아 있어 저장소 크기는 줄지 않습니다

---

## PR 체크리스트 (Checklist)

### 제출자 (Author)
- [x] 로컬에서 실행 및 기능 테스트 완료
- [ ] 관련 이슈 번호 연결
- [x] 커밋 메시지 컨벤션 준수
- [x] 불필요한 디버그 로그 / 주석 제거
- [x] 충돌(Conflict) 없음 확인
