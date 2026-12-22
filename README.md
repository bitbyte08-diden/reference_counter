# C++ 과제 01 : 레퍼런스 카운터 만들기

- 예상 소요 시간 : 1일 (8시간)

| 구분 | 구현 범위 | 완료 기준 |
|---|---|---|
| 기본 : `Rc<T>` | `ReferenceCounter`의 멤버 함수 4개와 `BasicRc`의 멤버 함수 13개 | 기본 테스트 30개 통과 |
| 심화 : `Arc<T>` | `AtomicReferenceCounter`의 멤버 함수 4개 추가 구현 | 기본 테스트 30개와 심화 테스트 36개 모두 통과 |

**기본 과제는 필수입니다.** 기본 과제를 마치고 시간이 남으면 심화 과제에도 도전해 보세요.

## 1. 과제 안내

수정할 C++ 파일은 2개입니다.

| 파일 | 기본 과제 | 심화 과제 |
|---|---|---|
| [`reference_counter.hpp`](reference_counter.hpp) | `BasicRc<T, Counter>`의 멤버 함수 13개 구현 | 기존 구현을 재사용하되 여러 스레드에서 안전하게 동작하는지 확인 |
| [`reference_counter.cpp`](reference_counter.cpp) | 파일 상단의 `ReferenceCounter` 멤버 함수 4개 구현 | 그 아래의 `AtomicReferenceCounter` 멤버 함수 4개 구현 |

`BasicRc`는 클래스 템플릿입니다. 컴파일러가 각 타입에 맞는 코드를 생성할 때 함수 본문을 볼 수 있도록 `BasicRc`의 멤버 함수는 헤더에 구현하세요.

### 핸들과 제어 블록

이 과제에서는 `Rc<T>`와 `Arc<T>` 타입의 객체를 **핸들**이라고 부릅니다. 핸들은 비어 있거나 객체 하나를 소유합니다. 여러 핸들이 같은 객체를 함께 소유할 수도 있습니다.

`Rc<T>`와 `Arc<T>`는 같은 `BasicRc` 템플릿을 사용하며, 카운터의 타입만 다릅니다.

```cpp
template <typename T>
using Rc = BasicRc<T, ReferenceCounter>;

template <typename T>
using Arc = BasicRc<T, AtomicReferenceCounter>;
```

두 타입 모두 복사와 이동 규칙은 같습니다. 같은 객체를 소유한 핸들의 `m_block`은 모두 하나의 **제어 블록**을 가리킵니다. 빈 핸들의 `m_block`은 `nullptr`입니다.

제어 블록에는 두 멤버가 있습니다.

- `ptr`은 핸들이 소유한 객체의 주소를 담습니다.
- `refs`는 그 객체의 소유자 수를 관리하는 카운터입니다.

### 구현 규칙

- 구현할 함수에서 `RC_TODO();`를 지우고 본문을 작성하세요. 생성자의 멤버 초기화 목록이나 `private` 보조 함수를 사용해도 됩니다. 필요 없어진 `[[maybe_unused]]`는 지워도 됩니다.
- 주어진 데이터 멤버, 공개 함수의 시그니처, 타입 별칭은 그대로 유지하세요. 소유자 수는 직접 구현한 카운터로 관리하세요. 기존 스마트 포인터나 외부 참조 카운팅 라이브러리는 사용할 수 없습니다.
- `new T(...)`로 생성한 단일 객체만 다룹니다. 메모리 할당은 항상 성공하고 소유자 수는 `std::size_t`의 범위를 넘지 않는다고 가정합니다. 배열, 약한 참조, 순환 참조 처리, 사용자 정의 삭제자는 구현하지 않아도 됩니다.
- `reference_counter.cpp`에서 `// Do not modify the code below.`로 시작하는 주석부터 파일 끝까지는 테스트 코드입니다. **테스트 코드, `RC_TODO` 매크로 정의, `CMakeLists.txt`는 수정하지 마세요.**

## 2. 기본 과제 : 단일 스레드에서 사용하는 `Rc<T>`

### 1단계 : `ReferenceCounter` 구현

카운터는 객체를 소유한 핸들의 수를 관리합니다. 객체와 제어 블록은 마지막 소유자인 핸들이 해제합니다. 각 카운터는 독립적으로 동작하며 복사할 수 없습니다.

| 함수 | 동작과 반환값 |
|---|---|
| `ReferenceCounter()` | 소유자 수를 0으로 초기화합니다. |
| `retain()` | 소유자 수를 1 늘립니다. |
| `release()` | 소유자 수가 0보다 크면 1 줄입니다. **1에서 0으로 줄어들 때만 `true`를 반환합니다.** 그 외에는 `false`를 반환하며, 이미 0이면 값을 유지합니다. |
| `count() const` | 현재 소유자 수를 그대로 반환합니다. |

값이 0으로 돌아온 카운터도 `retain()`을 호출하면 다시 사용할 수 있습니다.

### 2단계 : 핸들 생성과 상태 조회, 소유권 해제

이 단계부터는 `reference_counter.hpp`에 있는 `BasicRc`를 구현합니다.

| 함수 | 동작과 반환값 |
|---|---|
| `BasicRc()` | 빈 핸들을 만듭니다. |
| `explicit BasicRc(T* ptr)` | `ptr`이 `nullptr`이면 빈 핸들을 만듭니다. 유효한 객체를 가리키면 새 핸들이 그 객체의 첫 소유자가 되며, 소유자 수는 1입니다. |
| `get() const` | 객체의 주소를 반환합니다. 빈 핸들이면 `nullptr`을 반환합니다. |
| `use_count() const` | 같은 객체를 소유한 핸들의 수를 반환합니다. 빈 핸들이면 0을 반환합니다. |
| `explicit operator bool() const` | 핸들이 비어 있으면 `false`를 반환합니다. 객체를 소유하고 있다면 그 값이 0이어도 `true`를 반환합니다. |
| `operator*() const` | 객체에 대한 참조 `T&`를 반환합니다. |
| `operator->() const` | 객체를 가리키는 포인터 `T*`를 반환합니다. |
| `reset()` | 핸들을 비우고 소유자 수를 1 줄입니다. 이미 비어 있다면 아무 일도 하지 않습니다. |
| `~BasicRc()` | 핸들이 소멸할 때 객체를 소유하고 있다면 소유자 수를 1 줄입니다. |

핸들을 비워도 다른 소유자가 남아 있으면 객체와 제어 블록은 유지해야 합니다. **마지막 소유자가 사라질 때 객체와 제어 블록을 각각 정확히 한 번 해제하세요.**

핸들의 상태를 조회하거나 `*` 또는 `->`로 객체에 접근해도 소유자 수는 바뀌지 않습니다. `get()`으로 객체의 주소를 얻어도 소유권은 생기지 않습니다. 소유권을 공유하려면 핸들을 복사하세요.

호출자는 같은 원시 포인터를 생성자에 두 번 넘기거나 직접 `delete`하지 않는다고 가정합니다. 빈 핸들에는 `*`나 `->`를 사용하지 않습니다.

### 3단계 : 복사 생성과 복사 대입

핸들을 복사하면 원본과 복사본이 같은 객체를 소유합니다. 객체 자체를 복제하지 않으며 원본 핸들의 상태도 바뀌지 않습니다.

| 함수 | 동작 |
|---|---|
| `BasicRc(const BasicRc& other)` | 원본이 비어 있으면 빈 핸들을 만듭니다. 원본이 객체를 소유하고 있으면 소유자 수가 1 늘어납니다. |
| `operator=(const BasicRc& other)` | 기존 소유권을 해제하고 원본과 같은 객체를 공유합니다. 원본이 비어 있으면 대입 대상도 비웁니다. |

### 4단계 : 이동 생성과 이동 대입

서로 다른 핸들 사이에서 소유권을 옮기면 원본 핸들은 비어 있는 상태가 됩니다. 이동 후에도 원본 핸들을 다시 사용할 수 있습니다.

| 함수 | 동작 |
|---|---|
| `BasicRc(BasicRc&& other)` | 원본의 소유권을 그대로 넘겨받으므로 소유자 수가 늘지 않습니다. 원본이 비어 있으면 빈 핸들을 만듭니다. |
| `operator=(BasicRc&& other)` | 기존 소유권을 해제하고 원본의 소유권을 넘겨받습니다. 원본이 비어 있으면 대입 대상도 비웁니다. |

복사 대입 연산자와 이동 대입 연산자는 모두 대입 대상에 대한 참조(`BasicRc&`)를 반환해야 합니다. 대입으로 기존 객체의 소유자 수가 0이 되면 대입 연산자가 반환하기 전에 그 객체를 해제하세요.

### 5단계 : 자기 대입과 공유 중인 핸들 간의 대입

**자기 자신에게 대입할 때는 복사든 이동이든 핸들의 상태를 그대로 유지하세요.** 아래 표의 각 행은 서로 독립적인 예시입니다.

| 대입 전 | 연산 | 대입 후 |
|---|---|---|
| `a`만 객체를 소유함 | `a = a` 또는 `a = std::move(a)` | 객체의 주소와 소유자 수가 그대로입니다. |
| `a`와 `b`만 같은 객체를 소유함 | `a = b` | 두 핸들이 계속 같은 객체를 소유합니다. 소유자 수는 2입니다. |
| `a`와 `b`만 같은 객체를 소유함 | `a = std::move(b)` | `b`는 비고 `a`만 객체를 소유합니다. 소유자 수는 1입니다. |
| `a`만 객체를 소유하고 `b`는 비어 있음 | `a = b` 또는 `a = std::move(b)` | 기존 객체가 소멸하고 두 핸들 모두 비어 있습니다. |

## 3. 기본 과제 빌드 및 제출

### 첫 빌드와 테스트

C++17을 지원하는 컴파일러와 CMake 3.20 이상이 필요합니다. 외부 테스트 라이브러리는 필요하지 않습니다. Windows에서는 Visual Studio의 C++ 데스크톱 개발 도구를 설치한 뒤 Developer PowerShell을 사용하면 됩니다.

압축을 풀고 `CMakeLists.txt`가 있는 폴더에서 다음 명령을 실행하세요.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug -R "^s1_" --output-on-failure
```

처음에는 아직 구현하지 않은 함수가 있어 **빌드에 성공해도 1단계 테스트 5개가 모두 실패합니다.** 오류 메시지에서 `[ TODO ]` 뒤에 나오는 파일 이름과 줄 번호를 확인하세요.

코드를 수정할 때마다 두 번째 명령으로 다시 빌드한 뒤 세 번째 명령으로 테스트하세요. 다음 단계로 넘어갈 때는 아래 표를 참고해 `^s1_`을 해당 단계의 필터로 바꾸세요.

### 기본 과제 제출 전 확인

```sh
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

출력에 `100% tests passed`가 표시되고 실행한 테스트가 총 30개인지 확인하세요. 기본 빌드에서는 심화 테스트를 실행하지 않으므로 `AtomicReferenceCounter`의 네 함수에는 `RC_TODO();`를 남겨 두어도 됩니다.

기본 테스트를 모두 통과하면 **`reference_counter.hpp`와 `reference_counter.cpp` 두 파일을 제출하세요.**

## 4. 심화 과제 : 여러 스레드에서 사용하는 `Arc<T>`

심화 과제에서는 여러 스레드가 하나의 객체를 안전하게 공유할 수 있도록 `Arc<T>`를 구현합니다. 두 스레드가 동시에 각자의 핸들을 비우더라도 마지막 소유자가 객체를 정확히 한 번만 해제해야 합니다.

### 6단계 : 원자적 카운터 `AtomicReferenceCounter` 구현

`reference_counter.cpp`에서 `AtomicReferenceCounter`의 멤버 함수 4개를 구현하세요. 헤더에 선언된 `std::atomic<std::size_t>` 타입의 `count_`를 사용합니다. `BasicRc`에 단일 스레드에서만 안전한 코드가 있다면 함께 수정하세요. 수정 후에도 기본 테스트를 모두 통과해야 합니다.

| 함수 | 동작과 반환값 |
|---|---|
| `AtomicReferenceCounter()` | 소유자 수를 0으로 초기화합니다. |
| `retain()` | 여러 스레드가 동시에 호출하더라도 호출할 때마다 소유자 수가 1씩 늘어납니다. |
| `release()` | 소유자 수가 0보다 크면 1 줄입니다. **여러 스레드가 동시에 호출해도 소유자 수를 1에서 0으로 바꾼 호출만 `true`를 반환합니다.** 나머지는 `false`를 반환하며, 이미 0이면 값을 유지합니다. |
| `count() const` | 현재 소유자 수를 원자적으로 읽어 반환합니다. |

#### 두 스레드가 동시에 `release()`를 호출하면 어떻게 될까요?

소유자 수가 1인 카운터를 생각해 보세요. 두 스레드가 모두 1을 읽고 각각 0을 기록하면, 양쪽 모두 자신이 마지막 소유자라고 판단할 수 있습니다. 읽기와 쓰기가 각각 원자적이어도 그 사이에 다른 스레드가 끼어들 수 있습니다.

두 호출 중 하나만 `true`를 반환하려면 값을 확인하고 갱신하는 과정을 어떻게 동기화해야 할까요?

구현할 때는 다음 세 가지를 확인하세요.

- 카운터만 따로 테스트할 때는 값이 0이 된 뒤에도 다시 늘릴 수 있습니다. 하지만 제어 블록을 해제한 뒤에는 그 안에 있던 카운터에 접근할 수 없습니다.
- `release()`가 `false`를 반환한 직후에 다른 스레드가 마지막 참조를 해제할 수 있습니다. 소유권을 해제한 핸들로 이전 제어 블록에 다시 접근하지 마세요.
- 각 스레드가 소유권을 해제하기 전에 수행한 작업의 결과를 마지막 소유자가 볼 수 있어야 합니다. 객체가 소멸하기 전에 이 조건을 만족하도록 동기화하세요. 처음에는 원자 연산의 기본 메모리 순서인 `std::memory_order_seq_cst`를 사용해도 됩니다. 더 약한 메모리 순서로 최적화하는 것은 선택 사항입니다.

### 심화 테스트 실행하기

기본 과제의 빌드 설정을 그대로 유지하려면 심화 과제는 별도의 `build-arc` 폴더에 빌드하세요.

```sh
cmake -S . -B build-arc -DCMAKE_BUILD_TYPE=Debug -DENABLE_ARC=ON
cmake --build build-arc --config Debug
ctest --test-dir build-arc -C Debug -L arc --output-on-failure
```

`-L arc`를 지정하면 심화 테스트 36개만 실행합니다. 이 중 30개는 기본 테스트에서 사용한 타입을 `Arc<T>`와 `AtomicReferenceCounter`로 바꿔 실행합니다. 나머지 6개는 각각 작업 스레드 8개를 사용해 다음 동작을 확인합니다.

| 동시성 테스트 | 통과 조건 |
|---|---|
| `arc_s6_concurrent_retain` | 각 스레드가 `retain()`을 4,000번씩 호출하면 소유자 수는 32,000이 됩니다. |
| `arc_s6_concurrent_release` | `release()`를 총 32,000번 호출하면 소유자 수가 32,000에서 0으로 줄어듭니다. `true`를 반환하는 호출은 하나뿐입니다. |
| `arc_s6_competing_last_release` | 소유자 수가 1일 때 8개 스레드가 각각 `release()`를 호출하면 한 번만 `true`를 반환합니다. 값은 0 아래로 내려가지 않으며 카운터를 다시 사용할 수 있습니다. |
| `arc_s6_mixed_counter_operations` | 메인 스레드가 참조 하나를 유지하는 동안 작업 스레드가 `retain()`과 `release()`를 반복해도 `release()`는 항상 `false`를 반환합니다. |
| `arc_s6_shared_lifetime` | 메인 스레드가 핸들을 비우면 소유자 수가 9에서 8로 줄어듭니다. 마지막 작업 스레드가 핸들을 비울 때 객체가 한 번만 소멸합니다. |
| `arc_s6_handle_contention` | 각 스레드가 핸들을 복사/이동/대입하고 비우는 과정을 반복해도 객체의 주소가 유지되고, 소유자 수와 소멸 횟수가 기댓값과 일치합니다. |

다음 명령은 동시성 테스트 6개를 각각 최대 20번 실행합니다. 중간에 실패한 테스트는 더 이상 반복하지 않습니다.

```sh
ctest --test-dir build-arc -C Debug -R "^arc_s6_" --repeat until-fail:20 --output-on-failure
```

### 심화 과제 제출 전 확인

```sh
cmake --build build-arc --config Debug
ctest --test-dir build-arc -C Debug --output-on-failure
```

필터를 지정하지 않으면 기본 테스트 30개와 심화 테스트 36개를 함께 실행합니다. 스레드 실행 순서에 따라 오류가 드러나지 않을 수 있으니, 테스트를 통과한 뒤에도 `release()`가 마지막 소유자를 올바르게 판별하는지 검토하세요.

**테스트 66개를 모두 통과하면 기본 과제와 같은 두 파일을 제출하세요.**

## 5. 실패한 테스트 확인하기

특정 테스트 케이스만 실행하려면 `-R` 뒤에 테스트 이름을 정확히 지정하세요. 이름 앞에 `^`를, 뒤에 `$`를 붙이면 이름이 완전히 일치하는 테스트만 실행됩니다.

```sh
ctest --test-dir build -C Debug -R "^s5_same_block_move$" --output-on-failure
ctest --test-dir build-arc -C Debug -R "^arc_s6_shared_lifetime$" --output-on-failure
```

| 메시지 또는 증상 | 확인할 내용 |
|---|---|
| `[ TODO ]` | 표시된 파일과 줄 번호를 찾아 해당 함수의 `RC_TODO();`를 실제 구현으로 바꾸세요. |
| `CHECK failed` | 표시된 줄에서 어떤 조건을 검사하는지 확인하세요. `expected`와 `actual`이 함께 출력되면 기댓값과 실제 값을 비교하세요. |
| `Unbalanced new/delete` | 기본 테스트에서 메모리 할당 횟수와 해제 횟수가 다릅니다. 객체와 제어 블록을 각각 언제 할당하고 해제했는지 확인하세요. |
| 비정상 종료 또는 간헐적인 실패 | 같은 메모리를 두 번 해제하거나 이미 해제된 제어 블록에 접근하는지 확인하세요. |

### CMake 없이 실행하고 싶다면?

프로젝트 폴더에서 컴파일러를 직접 실행해도 됩니다. 기본 테스트에는 `LAB_TEST_RC`를, 심화 테스트에는 `LAB_TEST_ARC`를 지정하세요. 한 번에 하나만 지정해야 합니다. 둘 다 생략하면 테스트 코드와 `main()`이 빌드에서 제외됩니다.

이렇게 빌드한 테스트 프로그램을 직접 실행하면 테스트가 하나라도 실패하는 즉시 종료됩니다.

#### GCC 또는 Clang

```sh
g++ -std=c++17 -Wall -Wextra -DLAB_TEST_RC reference_counter.cpp -o rc_tests
./rc_tests
g++ -std=c++17 -Wall -Wextra -pthread -DLAB_TEST_ARC reference_counter.cpp -o arc_tests
./arc_tests
```

Clang을 사용한다면 위 명령에서 `g++`를 `clang++`로 바꾸세요.

#### Visual Studio 개발자 명령 프롬프트

```bat
cl /nologo /EHsc /std:c++17 /utf-8 /W4 /DLAB_TEST_RC reference_counter.cpp /Fe:rc_tests.exe
.\rc_tests.exe
cl /nologo /EHsc /std:c++17 /utf-8 /W4 /DLAB_TEST_ARC reference_counter.cpp /Fe:arc_tests.exe
.\arc_tests.exe
```
