# [RELEASE] 시연 종료 최종본 — develop을 main에 반영

- 브랜치: `develop` → `main`

## 개요 (Overview)

GGC 2026 전시와 수업 발표가 끝난 시점의 `develop`을 `main`에 반영합니다. 지난 반영(#48, v0.1-beta) 이후 머지된 PR #49 ~ #55가 들어갑니다.

## 관련 이슈 (Related Issues)

---

## 변경 사항 (Changes)

- **제미니 AI 드론:** 원격 서버 keep-alive(#49), 선제 제안·한 단어 명령·WARDEN 코치(#50), 평소 코멘트·이벤트 대사·WARDEN 연결 판정 보정(#52), "해킹" 명령 거리 제한(#55)
- **웹 데모 게임:** `Jemini/web`(JS + Canvas)과 서버 CORS·웹 토큰(#54)
- **게임플레이·연출:** 여동생 적 해킹 화살표 4칸, 오프닝 컷신 30초, Map2 콜리전 수정(#55)
- **그래픽 설정:** 설정창 DISPLAY / GRAPHICS 탭, 프리셋, VRAM 기반 첫 실행 자동 설정, 레이트레이싱 끄기(#55)
- **정리:** GGC 자료 폴더 추적 제외(#53), 문서 스크린샷·원본 FBX·미사용 맵 삭제(#55)

---

## 스크린샷 / 영상 (Screenshots / Video)

없음

---

## 테스트 방법 (How to Test)

1. `main`을 받아 에디터 타깃 전체 빌드
2. `Map_Title`로 시작 → NEW GAME → 컷신 → Map1 → Map2 → 복도
3. 제미니 로컬 서버(`Jemini/run_server.py` 또는 패키지의 `jemini-server.exe`)를 띄운 상태에서 명령·WARDEN 설득 확인

**예상 결과:**
빌드 성공, 남은 맵 4개(Title / Map1 / Map2 / SaveCorridor)가 열리고 이동됨.

---

## 리뷰 포인트 (Review Focus)

- `Config/DefaultGame.ini`의 제미니 서버가 **로컬(`127.0.0.1:8000`, 토큰 빈 값)** 인 시연용 설정 그대로입니다. Render 서버는 지역 오류로 현재 쓰지 않습니다
- 맵 이동 시 제미니 배터리 +100(시연용 값)도 그대로입니다
- 삭제 커밋 이후 에디터 열기·패키징은 아직 확인 전입니다
- 머지 방식: 이력 보존을 위해 **Create a merge commit** 권장(Squash 비권장)

---

## PR 체크리스트 (Checklist)

### 제출자 (Author)
- [x] 로컬에서 실행 및 기능 테스트 완료
- [ ] 관련 이슈 번호 연결
- [x] 커밋 메시지 컨벤션 준수
- [x] 불필요한 디버그 로그 / 주석 제거
- [x] 충돌(Conflict) 없음 확인
