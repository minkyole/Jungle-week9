<div align="center">

# 📜 Week 09 · Lua 스크립팅 · 시퀀서 · 게임

**스크립트 시스템과 시네마틱 툴로 게임 만들기**

![C++](https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![DirectX 11](https://img.shields.io/badge/DirectX_11-107C10?style=for-the-badge&logo=xbox&logoColor=white)
![HLSL](https://img.shields.io/badge/HLSL-5E5E5E?style=for-the-badge)
![ImGui](https://img.shields.io/badge/ImGui-1E1E1E?style=for-the-badge)
![Lua](https://img.shields.io/badge/Lua-2C2D72?style=for-the-badge&logo=lua&logoColor=white)

*크래프톤 정글 게임테크랩 4기 · 9주차 · 팀 프로젝트*

</div>

---

## 📖 소개

엔진에 Lua 스크립팅과 시퀀서 에디터를 붙이고, 그 위에서 차량 축구 게임을 만들었습니다. 저는 **Lua ScriptSystem, 시퀀서 에디터, 게임 UI · 흐름**을 맡았습니다.

## 🙋 내가 맡은 부분

| | 기⁠능 | 내⁠용 |
|:---:|---|---|
| 📜 | **Lua** | ScriptSystem, ScriptComponent, Hot Reload, 게⁠임 API 바⁠인⁠딩, 드⁠래⁠그 앤 드⁠롭 연⁠결 |
| 🎬 | **시⁠퀀⁠서 에⁠디⁠터** | ImSequencer 타⁠임⁠라⁠인, 키 편⁠집 · 보⁠간 · 이⁠징, 카⁠메⁠라 바⁠인⁠딩, Save/Load, Lua `PlaySequence` |
| 🏎️ | **게⁠임** | Screen UI 렌⁠더⁠러, 메⁠인 메⁠뉴 · HUD · 결⁠과 화⁠면, 골 판⁠정, 오⁠디⁠오, 엔⁠딩 시⁠퀀⁠스 |

> 📂 **주요 파일:** `SequencerPanel.*`, `SequencerAdapter.*`, `ScriptSystem.cpp`, `ScriptComponent.*`

## 🔁 동작 흐름

```mermaid
%%{init: {"flowchart": {"htmlLabels": false}} }%%
flowchart TD
    subgraph Lua
    A[PIE 시작] --> B[Lua VM 생성]
    B --> C[ScriptComponent<br/>로드]
    C --> D[게임 API<br/>바인딩 · Tick]
    E[스크립트 파일<br/>변경] --> F[Hot Reload]
    F --> C
    end
    subgraph Sequencer
    G[트랙 · 키 편집] --> H[SequenceData<br/>저장]
    H --> I[SequencePlayer<br/>재생]
    I --> J[카메라 ·<br/>컴포넌트<br/>바인딩]
    end
    D -- PlaySequence --> I
```

## 🚀 빌드 및 실행

```bat
SlnGenerator.bat
```

생성된 `Hitori.slnx`를 Visual Studio 2022로 열고 빌드합니다. (Windows · x64)

## 👥 팀

| 팀⁠원 | 내 커⁠밋 |
|---|:---:|
| minkyole, jwinnie97, hhj-ini, goyoungchun | 56개 (merge 제⁠외) |

> 🏷️ 최종 제출본: [v1.0](https://github.com/minkyole/Jungle-week9/releases/tag/v1.0)

---

<div align="center">

[📚 전체 주차 보기 · Jungle-TechLab](https://github.com/minkyole/Jungle-TechLab)

</div>
