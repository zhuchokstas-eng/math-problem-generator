import hashlib
import os
import subprocess
import uuid

import requests
from dotenv import load_dotenv
from flask import Flask, render_template, request, send_file, abort, jsonify

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
load_dotenv(os.path.join(BASE_DIR, ".env"))
ENGINE = os.path.join(BASE_DIR, "program")
GENERATED_DIR = os.path.join(BASE_DIR, "generated")
os.makedirs(GENERATED_DIR, exist_ok=True)

AI_API_KEY = os.environ.get("AI_API_KEY")
AI_API_URL = "https://api.deepseek.com/chat/completions"
AI_MODEL = "deepseek-chat"
MAX_CHAT_MESSAGES = 40
MAX_MESSAGE_LEN = 20000

MAX_SEED_LEN = 200

THEME_LABELS = {
    "radical": "Избавление от внешнего радикала",
    "linear": "Линейные уравнения",
    "quadratic": "Квадратные уравнения",
    "linsystem": "Системы линейных уравнений",
    "motion": "Задачи на движение",
    "work": "Задачи на совместную работу",
    "progression": "Прогрессии",
    "mixture": "Проценты и смеси",
}
DEFAULT_THEME = "radical"

# темы, где сложность влияет на диапазон чисел (поддержано в движке)
DIFFICULTY_THEMES = {"radical", "linear", "quadratic", "linsystem", "motion", "work"}
DIFFICULTY_LABELS = {"easy": "Лёгкий", "normal": "Средний", "hard": "Сложный"}
DEFAULT_DIFFICULTY = "normal"

# темы с несколькими сюжетами внутри — можно выбрать, какие включать
THEME_STORIES = {
    "motion": [
        (0, "Катер по реке"),
        (1, "Поезд увеличил скорость"),
        (2, "Персонаж увеличил скорость"),
        (3, "Второй участник вдогонку"),
    ],
    "work": [
        (0, "Мастера"),
        (1, "Трубы"),
        (2, "Принтеры"),
        (3, "Принтеры для класса"),
    ],
    "progression": [
        (0, "Арифметическая: n-й член"),
        (1, "Арифметическая: сумма"),
        (2, "Геометрическая: n-й член"),
        (3, "Геометрическая: сумма"),
        (4, "АП → ГП (сложный)"),
    ],
    "mixture": [
        (0, "Кислота"),
        (1, "Соль"),
        (2, "Спирт"),
    ],
}

app = Flask(__name__)


def available_themes() -> list[str]:
    result = subprocess.run([ENGINE, "x", "1", "json", "output", "questions", "--list"],
                             capture_output=True, text=True, timeout=10)
    names = []
    for line in result.stdout.splitlines():
        name = line.split(" ", 1)[0].strip()
        if name:
            names.append(name)
    return names or [DEFAULT_THEME]


THEMES = available_themes()


def clean_seed(raw: str) -> str:
    raw = (raw or "").strip()
    if not raw:
        raw = uuid.uuid4().hex[:8]
    if len(raw) > MAX_SEED_LEN:
        abort(400, f"seed не длиннее {MAX_SEED_LEN} символов")
    return raw


def clean_themes(raw_list) -> list[str]:
    themes = []
    for raw in raw_list:
        theme = (raw or "").strip()
        if not theme:
            continue
        if theme not in THEMES:
            abort(400, f"неизвестная тема: {theme}")
        if theme not in themes:
            themes.append(theme)
    return themes or [DEFAULT_THEME]


def _stories_key(stories: dict[str, list[int]]) -> str:
    groups = []
    for t in sorted(stories):
        idxs = stories[t]
        if idxs:
            groups.append(f"{t}:{','.join(map(str, idxs))}")
    return ";".join(groups)


def safe_filename(seed: str, count: int, content: str, themes: list[str], difficulty: str,
                   stories: dict[str, list[int]]) -> str:
    key = f"{seed}\0{count}\0{content}\0{','.join(themes)}\0{difficulty}\0{_stories_key(stories)}"
    digest = hashlib.sha256(key.encode("utf-8")).hexdigest()[:24]
    return os.path.join(GENERATED_DIR, digest)


def clean_count(raw: str) -> int:
    try:
        count = int(raw)
    except (TypeError, ValueError):
        abort(400, "количество должно быть числом")
    if count < 1:
        abort(400, "количество должно быть положительным числом")
    return count


def clean_difficulty(raw: str) -> str:
    val = (raw or DEFAULT_DIFFICULTY).strip()
    if val not in DIFFICULTY_LABELS:
        abort(400, f"неизвестная сложность: {val}")
    return val


def clean_stories(themes: list[str]) -> dict[str, list[int]]:
    # у каждой темы свой список сюжетов — номера 0,1,2.. у разных тем
    # означают разное, поэтому чекбоксы в форме называются stories_<тема>
    # и разбираются независимо для каждой выбранной темы.
    result = {}
    for theme in themes:
        allowed = {idx for idx, _ in THEME_STORIES.get(theme, [])}
        if not allowed:
            continue
        idxs = []
        for raw in request.args.getlist(f"stories_{theme}"):
            try:
                idx = int(raw)
            except (TypeError, ValueError):
                abort(400, f"некорректный сюжет: {raw}")
            if idx not in allowed:
                abort(400, f"неизвестный сюжет {idx} для темы {theme}")
            idxs.append(idx)
        if idxs:
            result[theme] = idxs
    return result


def engine_flags(themes: list[str], difficulty: str, stories: dict[str, list[int]]) -> list[str]:
    flags = [f"--type={','.join(themes)}", f"--difficulty={difficulty}"]
    key = _stories_key(stories)
    if key:
        flags.append("--stories=" + key)
    return flags


def ensure_pdf(seed: str, count: int, content: str, themes: list[str], difficulty: str,
               stories: dict[str, list[int]]) -> str:
    basename = safe_filename(seed, count, content, themes, difficulty, stories)
    pdf_path = basename + ".pdf"
    if not os.path.exists(pdf_path):
        result = subprocess.run(
            [ENGINE, seed, str(count), "pdf", basename, content, *engine_flags(themes, difficulty, stories)],
            capture_output=True, text=True, timeout=20,
        )
        if result.returncode != 0 or not os.path.exists(pdf_path):
            abort(500, "не удалось собрать PDF: " + result.stderr)
    return pdf_path


def ensure_tex(seed: str, count: int, content: str, themes: list[str], difficulty: str,
               stories: dict[str, list[int]]) -> str:
    basename = safe_filename(seed, count, content, themes, difficulty, stories)
    tex_path = basename + ".tex"
    if not os.path.exists(tex_path):
        result = subprocess.run(
            [ENGINE, seed, str(count), "tex", basename, content, *engine_flags(themes, difficulty, stories)],
            capture_output=True, text=True, timeout=20,
        )
        if result.returncode != 0 or not os.path.exists(tex_path):
            abort(500, "не удалось собрать tex: " + result.stderr)
    return tex_path


@app.route("/")
def index():
    return render_template(
        "index.html",
        themes=THEMES,
        theme_labels=THEME_LABELS,
        default_theme=DEFAULT_THEME,
        difficulty_themes=sorted(DIFFICULTY_THEMES),
        difficulty_labels=DIFFICULTY_LABELS,
        default_difficulty=DEFAULT_DIFFICULTY,
        theme_stories=THEME_STORIES,
    )


def _request_params():
    seed = clean_seed(request.args.get("seed"))
    count = clean_count(request.args.get("count", 10))
    themes = clean_themes(request.args.getlist("theme"))
    difficulty = clean_difficulty(request.args.get("difficulty"))
    stories = clean_stories(themes)
    return seed, count, themes, difficulty, stories


def _extra_qs(themes: list[str], difficulty: str, stories: dict[str, list[int]]) -> str:
    parts = [f"theme={t}" for t in themes]
    if any(t in DIFFICULTY_THEMES for t in themes):
        parts.append(f"difficulty={difficulty}")
    for theme, idxs in stories.items():
        parts += [f"stories_{theme}={idx}" for idx in idxs]
    return "&".join(parts)


@app.route("/generate")
def generate():
    seed, count, themes, difficulty, stories = _request_params()
    ensure_pdf(seed, count, "questions", themes, difficulty, stories)
    story_labels = []
    for theme, idxs in stories.items():
        labels = [label for idx, label in THEME_STORIES.get(theme, []) if idx in idxs]
        if labels:
            story_labels.append(f"{THEME_LABELS.get(theme, theme)}: {', '.join(labels)}")
    theme_label = " + ".join(THEME_LABELS.get(t, t) for t in themes)
    return render_template("results.html", seed=seed, count=count,
                            theme_label=theme_label,
                            difficulty_label=DIFFICULTY_LABELS.get(difficulty)
                                if any(t in DIFFICULTY_THEMES for t in themes) else None,
                            story_labels=story_labels,
                            extra_qs=_extra_qs(themes, difficulty, stories))


@app.route("/preview.pdf")
def preview_pdf():
    seed, count, themes, difficulty, stories = _request_params()
    pdf_path = ensure_pdf(seed, count, "questions", themes, difficulty, stories)
    return send_file(pdf_path, as_attachment=False, download_name="problems.pdf")


@app.route("/download.pdf")
def download_pdf():
    seed, count, themes, difficulty, stories = _request_params()
    pdf_path = ensure_pdf(seed, count, "questions", themes, difficulty, stories)
    return send_file(pdf_path, as_attachment=True, download_name="problems.pdf")


@app.route("/download.tex")
def download_tex():
    seed, count, themes, difficulty, stories = _request_params()
    tex_path = ensure_tex(seed, count, "questions", themes, difficulty, stories)
    return send_file(tex_path, as_attachment=True, download_name="problems.tex")


@app.route("/download_answers.pdf")
def download_answers_pdf():
    seed, count, themes, difficulty, stories = _request_params()
    pdf_path = ensure_pdf(seed, count, "answers", themes, difficulty, stories)
    return send_file(pdf_path, as_attachment=True, download_name="answers.pdf")


@app.route("/deep")
def deep_chat():
    return render_template("deep.html", key_configured=bool(AI_API_KEY))


@app.route("/deep/api", methods=["POST"])
def deep_chat_api():
    if not AI_API_KEY:
        abort(503, "AI_API_KEY не настроен на сервере")

    data = request.get_json(silent=True) or {}
    messages = data.get("messages")
    if not isinstance(messages, list) or not messages:
        abort(400, "messages должен быть непустым списком")
    if len(messages) > MAX_CHAT_MESSAGES:
        abort(400, f"слишком длинная история (максимум {MAX_CHAT_MESSAGES} сообщений)")

    clean_messages = []
    for msg in messages:
        if not isinstance(msg, dict):
            abort(400, "некорректное сообщение")
        role = msg.get("role")
        content = msg.get("content")
        if role not in ("user", "assistant") or not isinstance(content, str):
            abort(400, "некорректное сообщение")
        if len(content) > MAX_MESSAGE_LEN:
            abort(400, f"сообщение длиннее {MAX_MESSAGE_LEN} символов")
        clean_messages.append({"role": role, "content": content})

    try:
        resp = requests.post(
            AI_API_URL,
            headers={"Authorization": f"Bearer {AI_API_KEY}"},
            json={"model": AI_MODEL, "messages": clean_messages},
            timeout=60,
        )
    except requests.RequestException as exc:
        abort(502, f"не удалось связаться с ИИ-сервисом: {exc}")

    if resp.status_code != 200:
        abort(502, f"ИИ-сервис вернул ошибку: {resp.status_code} {resp.text[:300]}")

    reply = resp.json()["choices"][0]["message"]["content"]
    return jsonify({"reply": reply})


if __name__ == "__main__":
    app.run(host="0.0.0.0", debug=True, port=5000)
