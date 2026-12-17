스토리, 시나리오 JSON 쓰는 법 (지금 코드 기준)

스토리 담당은 story/life.json, 데이터 담당은 scenarios/worlds.json
엔진이 이걸 어떻게 처리하는지는 ENGINE_SPEC.md
새 필드가 필요하면 먼저 바댜한테 말하기 (엔진 코드랑 맞춰야 함)


[제일 중요한 것]

세계가 달라도 스토리는 하나. 세계 차이는 시나리오의 params 수치로만 만듦
선택지에 "지원 받으면 +300" 같은 정책 효과를 직접 쓰지 않기 -> 같은 선택이 세계마다 달라지는 게 이 프로젝트 핵심
정책은 시나리오 수치(rent_support, child_support 등)로 만들고 스토리랑 yearly 규칙이 수식에서 그 수치를 읽음
같은 선택을 여러 세계에 넣어 비교하니까 장면의 선택지 개수, 순서는 세계 상관없이 같아야 함
  스토리 파일이 하나라 자동으로 지켜짐. 세계마다 다른 이야기를 보여주려면 if 조건 글이랑 weight 수식 쓰기


[단위]

금액은 만원, 소득/지출은 1년 기준
비율은 0~1 소수 (예: 금리 0.04)
참/거짓은 1/0 (married, in_seoul 등)
값 자리에는 숫자나 수식 문자열. 수식은 + - * / ( ), 비교, 논리, min, max, clamp. 비교/논리 결과는 1 아니면 0


[장면이랑 사건 차이]

장면(scenes) : 정해진 나이에 모든 인생에서 나오고 플레이어가 고름
사건(events) : 해마다 확률로 일어나거나 안 일어남. 선택 안 묻고 연대기에 한 줄 남음
고르는 일은 장면으로, "일어날 수도 있는 일"은 사건으로
사건 확률을 집안, 소득, 세계 수치로 조절하는 게 이 게임 재미


[스토리 파일 story/life.json]

    {
      "agent": { "age": 19, "income": 0, "assets": 300, "married": 0, "health": 85 },
      "start": "start",
      "scenes": [ ... ]
    }

agent : 인물 처음 속성. age는 꼭 있어야 함. 수식이나 글에서 쓰는 속성은 여기에 먼저 적기 (안 적으면 "모르는 이름" 오류)
start : 시작 장면 id. 없으면 첫 장면
scenes : 장면 목록. 순서는 상관없지만 age 순서대로 쓰기. 장면과 장면 사이에는 엔진이 yearly를 해마다 적용함


장면

    {
      "id": "seoul_univ",
      "age": 20,
      "text": [
        { "if": "rent_support > 0", "text": "서울 원룸 월세가 1년에 {rent_seoul}만원.\n청년 월세 지원 {rent_support}만원 덕분에 숨통이 트인다." },
        { "text": "서울 원룸 월세가 1년에 {rent_seoul}만원.\n생활비가 빠듯하다." }
      ],
      "choices": [ ... ]
    }

id : 고유 이름. 겹치면 뒤에 쓴 게 앞에 걸 그냥 덮어씀 (주의)
age : 이 장면이 나오는 나이
text : 글 하나, 아니면 [{ "if": 조건, "text": 글 }] 목록. 조건이 참인 첫 글을 씀
  마지막엔 if 없는 기본 글 두기 (조건이 다 거짓이면 빈 글 나옴)
글 안의 {수식}은 값으로 바뀜. 반올림 + 천 단위 쉼표 ({assets} -> 3,000). 줄바꿈은 \n
  금액은 {assets}만원처럼 만원을 바로 붙여 쓰기 -> 1억 넘으면 자동으로 "7억 558만원"처럼 나옴
글에 특정 정치 성향 드러내지 않기
화면은 한글 완성형 2350자(ui/imgui/KoreanCommon.inc) 기준이라 아주 드문 글자나 자모(ㅋㅋ 등)는 안 나올 수 있음 -> 새 글 쓰면 화면에서 확인


선택지

결과가 정해진 경우

    { "text": "서울의 대학에 진학한다", "next": "seoul_univ",
      "set": { "in_seoul": 1, "student": 1, "income": 1800 },
      "log": "서울의 대학에 진학했다." }

결과가 확률인 경우

    { "text": "아르바이트를 늘린다", "next": "first_job",
      "outcomes": [
        { "weight": 0.7, "set": { "income": "income + 600" }, "log": "아르바이트를 늘려 생활비를 메웠다." },
        { "weight": 0.3, "set": { "income": "income + 600", "health": "health - 5" }, "log": "아르바이트에 치여 건강이 나빠졌다." }
      ] }

text : 선택지 문구
next : 다음 장면 id. 없는 id면 오류 (restart 선택지만 빼도 됨)
set : 속성 이름 -> 새 값(숫자나 수식)
  더하는 게 아니라 새 값을 넣는 거라서 "소득 600 올리기"는 "income": "income + 600"
  한 set 안의 수식은 전부 옛 값으로 계산하고 한꺼번에 넣음 (키 순서 상관없음)
log : 연대기에 남길 문장. 과거형, 나이 없이 쓰기 (엔진이 앞에 "21세, " 붙임). {수식} 쓸 수 있음. log 없으면 연대기에 안 남음
outcomes : 결과 목록. weight 비율대로 하나만 뽑힘. 합이 1 아니어도 됨. weight에 수식 가능, 음수는 0
  결과마다 set, log를 가짐 (둘 다 없어도 됨)
  outcomes가 없으면 선택지의 set/log가 그대로 결과
restart: true : 인생 처음부터 다시. 마지막 장면에서 씀


사건 (events)

    { "id": "parent_care", "if": "age >= 35 && age <= 52",
      "chance": "parent_care_chance * (1.4 - 0.4 * family)",
      "outcomes": [
        { "weight": 0.4, "set": { "caring": 0.6 }, "log": "부모님을 요양 시설에 모셨다." },
        { "weight": 0.6, "set": { "caring": 1 },   "log": "부모님을 직접 돌봤다." }
      ] }

id : 사건 이름. 장면 id나 다른 사건 id랑 겹치면 오류
if : (없어도 됨) 조건. 참인 해에만 판정. 나이 범위, 상태(job_stable, married) 등
chance : 한 해에 일어날 확률. 0~1로 맞춰짐. 평균 몇 번 일어나는지 = 확률 x 조건이 참인 해 수
repeat : true면 여러 번 일어날 수 있음. 기본은 한 인생에 한 번
결과 : outcomes(가중치로 하나) 아니면 set/log. 쓰는 법은 선택지랑 같음
log 앞에는 사건이 일어난 해 나이가 붙음. log 없으면 연대기에 안 남음
events 배열 순서대로 판정. 앞 사건 결과가 뒤 사건 if, chance에 바로 반영됨
사건이 장면에 영향 주려면 사건이 속성을 바꾸고 장면의 text if나 weight가 그 속성을 읽게 함
  예) 연애 사건이 dating을 1로 -> 결혼 장면 weight에 dating을 곱함
확률에 집안(family: 0 어려움, 1 평범, 2 넉넉)을 곱하면 출발점이 확률을 바꿈. 세계 수치(..._chance)를 곱하면 시대가 확률을 바꿈
사건은 선택을 못 묻고, 조건 따라 장면을 건너뛰게 할 수도 없음 (같은 선택 목록으로 비교하려면 장면 순서가 모든 세계에서 같아야 해서)


확률 쓸 때

세계마다 확률이 달라지게 하려면 weight에 시나리오 수치 넣기 (예: "weight": "in_seoul + (1 - in_seoul) * local_job_survival")
결과 weight를 x랑 1 - x로 쓰면 합이 1로 맞음. clamp(..., 0.05, 0.95)로 너무 크거나 작은 값 막기
선택 한 번에 난수는 하나라 결과 개수가 달라도 비교는 공정함. 그래도 선택지 개수, 순서는 바꾸지 않기


연대기 문장

"결혼한다"보다 "집값이 부담돼 결혼을 미뤘다."처럼 뭘 했고 왜 그랬는지 보이게
세계마다 결과가 다르면 outcomes로 나눠서 각각 log 쓰기 (예: 되면 "늦게 결혼했다", 안 되면 "여전히 집값이 부담돼 결혼하지 못했다")
두 세계 연대기를 나란히 놨을 때 차이가 읽히는 문장이 좋음


마지막 장면

선택지는 { "text": "처음부터 다시", "restart": true }
인생 요약은 마지막 장면 text에 {assets}, {house_value}, {debt}, {pension} 같은 수식으로 직접 씀


[시나리오 파일 scenarios/worlds.json]

    {
      "defaults": { "living_cost": 1400, "rent_support": 0, "child_support": 0 },
      "yearly": { "assets": "assets + income - living_cost", "income": "income * (1 + wage_growth)" },
      "worlds": [
        { "key": "baseline", "name": "기본", "desc": "지금의 제도가 이어지는 세계.", "params": {} },
        { "key": "housing_support", "name": "주거 지원", "desc": "...", "params": { "rent_support": 500 } }
      ]
    }

defaults : 모든 세계의 기본 수치. 세계 params에서 바꿀 수치는 여기에 먼저 적기 (안 적으면 다른 세계에서 "모르는 이름" 오류)
yearly : 매년 한 번 적용되는 규칙. 이름은 속성, 값은 수식
  전부 옛 값으로 계산하고 한꺼번에 넣은 다음 나이 +1. 규칙 안의 age는 해 바뀌기 전 나이
  세계끼리 규칙은 같고 수치만 다름
worlds : 세계 목록. 적은 순서가 화면 목록 순서
  key : 엔진, 테스트에서 쓰는 이름. 영어 소문자랑 밑줄
  name, desc : 화면에 보이는 이름이랑 한 줄 설명. 어떤 세계인지 중립적으로
  params : defaults랑 다른 수치만 적기. 기본 세계는 {}
세계 이름, 설명에 특정 정치 성향 드러내지 않기


지금 속성 (agent)

age, income(연봉), partner_income, assets(현금, 마이너스 가능), debt, deposit(보증금), house_value, pension(적립),
married, children, in_seoul, own_home, student, job_stable, skill, health, caring,
family(집안: 0 어려움, 1 평범, 2 넉넉, 첫 장면 origin에서 정해짐), dating(연애 중), had_pandemic, had_recession(그 사건 겪었는지, 밸런스 집계용)
순자산 = assets + deposit + house_value - debt
새 속성은 agent에 적고 yearly나 set에서 쓰면 됨


시대 상황(세계) 추가하는 법

정책 세계 말고 감염병 재유행, 금융위기 같은 시대 상황도 세계로 만듦
사건 확률(pandemic_chance, recession_chance), 시작 시점(pandemic_from, recession_from), 충격 크기(recession_house_drop, wage_growth, interest_rate)를 params로 바꾸면 됨
사건 쪽은 events의 chance, if가 이 수치를 읽음


새 정책(수치) 넣는 순서

1) docs/policy_research.md에서 그 정책 "게임" 줄 확인. 필요하면 조사부터 갱신 (출처, 기준일)
2) defaults에 수치 이름이랑 기본값(보통 0) 추가
3) 그 수치를 어디서 읽을지 정하기. 매년 효과면 yearly, 선택 한 번에 영향이면 스토리의 set / weight / if
4) 세계 params에 값 넣기
5) 스토리 글에 효과가 보이게 if 글 하나 추가 (예: "if": "rent_support > 0")


수치 출처

정책 세계 수치는 docs/policy_research.md 근거(출처, 계산, 기준일)로 넣음. 바꾸거나 새로 넣을 때도 거기 근거 따르고 어디서 왔는지 남기기
실제 정책을 단순하게 바꿔서 넣었으면 (예: 소득 조건 뺌) 그것도 문서에 적기


[다 쓰고 확인할 것]

JSON 문법 (쉼표, 따옴표, 괄호)
수식에 쓴 이름이 agent나 defaults에 있는지
장면 id 안 겹치는지, next가 다 있는 장면을 가리키는지
마지막 장면에 restart 선택지 있는지
사건 id 안 겹치는지, chance랑 if에 쓴 이름이 다 있는지
글 마지막에 조건 없는 기본 글 있는지
단위(만원, 연) 맞는지
sim_engine_test 돌려서 모든 세계가 끝까지 오류 없이 도는지
balance_report로 세계 간 차이가 생각한 대로인지 (전체 평균에 묻히는 정책은 그 정책이 닿는 사람들로 나눠서 보기)
