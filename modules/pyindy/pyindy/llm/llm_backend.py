"""
LLM の接続設定（robot_config.system_parameters の name: "llm"）と、LLM が使えないときの扱い

llm の文書の形:
    {"name": "llm",
     "config": {
        "active": "openai",                       # 使う backend の名前
        "backends": {
            "openai": {"url": ..., "model": ..., "api_key": ...,
                       "embed_api": null,          # 埋め込みを使わないときは null
                       "system_prompt_suffix": ...},  # 対話の system prompt の後ろに付ける指示
            "local":  {"url": ..., "model": ..., "api_key": "NONE",
                       "embed_api": {"url": ..., "model": ..., "api_key": ..., "dimensions": 384}}},
        "fallback": {"interval_sec": 60,
                     "utterances": {"not_configured": ..., "unavailable": ...}}}}

llm の文書がある場合は、その接続設定（url・model・api_key・埋め込み）を各プロセスの設定より優先する。
llm の文書が無い場合は、各プロセスの設定をそのまま使う。
"""
import os
import time
from logging import getLogger
from typing import Any, Dict, Optional

PARAM_NAME = "llm"
PLACEHOLDER_KEYS = ("", "NONE", "EMPTY", "NULL")

# 失敗の区分
NOT_CONFIGURED = "not_configured"  # API キーが無い（API を呼ぶ前にわかる）
UNAVAILABLE = "unavailable"        # キーの誤り・残高切れ・モデル名の誤り・サーバに接続できない
TRANSIENT = "transient"            # タイムアウト・サーバ側の一時的なエラー・流量制限
SPEAKABLE_ERRORS = (NOT_CONFIGURED, UNAVAILABLE)

DEFAULT_FALLBACK = {
    "interval_sec": 60,
    "utterances": {
        NOT_CONFIGURED: "ごめんなさい、まだお話しする準備ができていません。LLM の設定をお願いします。",
        UNAVAILABLE: "ごめんなさい、いまはうまくお話しできません。LLM の設定を確認してください。",
    },
}


def is_openai_url(url: Optional[str]) -> bool:
    return bool(url) and "api.openai.com" in str(url)


def has_api_key(api_key: Optional[str]) -> bool:
    return api_key is not None and str(api_key).strip().upper() not in PLACEHOLDER_KEYS


def resolve_api_key(url: Optional[str], api_key: Optional[str]) -> str:
    """
    API キーを決める

    設定のキーがあればそれを使う。無い（空・NONE・EMPTY）ときは、URL が OpenAI なら環境変数 OPENAI_API_KEY を使う。
    どちらも無いときは "EMPTY"（ローカルの OpenAI 互換サーバはキーを見ない）。
    """
    if has_api_key(api_key):
        return str(api_key).strip()
    if is_openai_url(url):
        env_key = os.environ.get("OPENAI_API_KEY", "")
        if has_api_key(env_key):
            return env_key.strip()
    return "EMPTY"


def is_configured(url: Optional[str], api_key: Optional[str]) -> bool:
    """API を呼べる設定か（OpenAI の URL でキーが無ければ False）"""
    return bool(url) and (not is_openai_url(url) or has_api_key(resolve_api_key(url, api_key)))


def load_llm_config(mongo_client) -> Optional[Dict[str, Any]]:
    """ロボットDB の robot_config.system_parameters から llm の config を読む。無ければ None"""
    doc = mongo_client["robot_config"]["system_parameters"].find_one({"name": PARAM_NAME})
    return doc.get("config") if doc else None


def active_backend(llm_config: Optional[Dict[str, Any]]) -> Optional[Dict[str, Any]]:
    """llm の config から、active の backend の設定を返す。llm の config が無ければ None"""
    if not llm_config:
        return None
    name = llm_config.get("active")
    backends = llm_config.get("backends") or {}
    if name not in backends:
        raise ValueError(f"llm の active（{name}）が backends（{', '.join(backends)}）にありません")
    return backends[name]


def fallback_config(llm_config: Optional[Dict[str, Any]]) -> Dict[str, Any]:
    conf = dict(DEFAULT_FALLBACK)
    given = (llm_config or {}).get("fallback") or {}
    conf["interval_sec"] = given.get("interval_sec", conf["interval_sec"])
    conf["utterances"] = {**DEFAULT_FALLBACK["utterances"], **(given.get("utterances") or {})}
    return conf


def apply_llm_config(params: Dict[str, Any], llm_config: Optional[Dict[str, Any]],
                     dialogue: bool = True) -> Dict[str, Any]:
    """
    各プロセスの設定（"llm" と "embed_api" を持つ辞書）に、llm の config の接続設定を入れる（params を書き換えて返す）

    - llm["url"]・llm["model"]・llm["api_key"] を、active の backend の値にする
    - embed_api を、各プロセスの設定（chromadb の置き場所 embed_db など）と backend の接続設定を合わせたものにする。
      backend の embed_api が null なら None（埋め込みを使わない）
    - dialogue が True なら、backend の system_prompt_suffix を llm["system_prompt"] の後ろに付ける
      （記憶の要約や話しかけの判定など、決まった形式で出力させるプロセスでは False にする）
    - llm["fallback"] に、LLM が使えないときの発話の設定を入れる
    llm の config が無ければ、接続設定は変えない（fallback は既定値を入れる）
    """
    llm = params.setdefault("llm", {})
    llm["fallback"] = fallback_config(llm_config)
    backend = active_backend(llm_config)
    if backend is None:
        return params

    for key in ("url", "model"):
        if backend.get(key):
            llm[key] = backend[key]
    llm["api_key"] = backend.get("api_key", "")

    suffix = backend.get("system_prompt_suffix")
    if dialogue and suffix:
        llm["system_prompt"] = (llm.get("system_prompt") or "").rstrip() + "\n" + suffix.strip()

    if backend.get("embed_api"):
        params["embed_api"] = {**(params.get("embed_api") or {}), **backend["embed_api"]}
    else:
        params["embed_api"] = None
    return params


def classify_error(e: Exception) -> str:
    """LLM の呼び出しの例外を、失敗の区分に分ける"""
    import openai

    if isinstance(e, openai.APITimeoutError):
        return TRANSIENT
    if isinstance(e, openai.APIConnectionError):
        return UNAVAILABLE  # 接続を拒否された・名前が引けない（サーバが止まっている、URL の誤り）
    if isinstance(e, (openai.AuthenticationError, openai.PermissionDeniedError, openai.NotFoundError)):
        return UNAVAILABLE
    if isinstance(e, openai.RateLimitError):
        body = getattr(e, "body", None) or {}
        code = str(body.get("code") or body.get("type") or "") if isinstance(body, dict) else ""
        if "quota" in code or "credit" in code or "insufficient_quota" in str(e):
            return UNAVAILABLE  # 残高切れ
        return TRANSIENT
    return TRANSIENT


def describe_error(kind: Optional[str], url: str = "") -> str:
    """ログに出す、失敗の原因の説明"""
    if kind == NOT_CONFIGURED and not url:
        return "LLM: URL が未設定です（robot_config.system_parameters の llm）"
    if kind == NOT_CONFIGURED:
        return ("LLM: OpenAI の API キーが未設定です"
                "（robot_config.system_parameters の llm の api_key、または環境変数 OPENAI_API_KEY）")
    if kind == UNAVAILABLE:
        return (f"LLM: {url} を使えません（API キー・残高・モデル名・サーバの起動を確認してください。"
                "設定は robot_config.system_parameters の llm）")
    return f"LLM: {url} の応答が得られませんでした（一時的なエラー）"


class FallbackUtterance:
    """LLM が使えないときに話す定型文。同じ区分の定型文は interval_sec に 1 回だけ返す"""

    def __init__(self, conf: Optional[Dict[str, Any]] = None, clock=time.monotonic):
        conf = conf or fallback_config(None)
        self._interval = float(conf.get("interval_sec", DEFAULT_FALLBACK["interval_sec"]))
        self._utterances = conf.get("utterances") or DEFAULT_FALLBACK["utterances"]
        self._last: Dict[str, float] = {}
        self._clock = clock
        self._logger = getLogger(__name__)

    def get(self, kind: Optional[str]) -> str:
        """区分 kind の定型文。話さない区分か、前に話してから interval_sec 経っていなければ空文字"""
        if kind not in SPEAKABLE_ERRORS:
            return ""
        now = self._clock()
        last = self._last.get(kind)
        if last is not None and now - last < self._interval:
            return ""
        self._last[kind] = now
        return self._utterances.get(kind, "")
