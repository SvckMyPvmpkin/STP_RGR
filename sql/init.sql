CREATE TABLE IF NOT EXISTS endpoints (
    id                   SERIAL PRIMARY KEY,
    name                 VARCHAR(120) NOT NULL,
    host                 VARCHAR(255) NOT NULL,
    port                 INTEGER      NOT NULL CHECK (port BETWEEN 1 AND 65535),
    interval_sec         INTEGER      NOT NULL DEFAULT 10 CHECK (interval_sec > 0),
    failure_threshold    INTEGER      NOT NULL DEFAULT 3 CHECK (failure_threshold > 0),
    status               VARCHAR(20)  NOT NULL DEFAULT 'Unknown'
                             CHECK (status IN ('Unknown', 'Healthy', 'Degraded', 'Down')),
    consecutive_failures INTEGER      NOT NULL DEFAULT 0 CHECK (consecutive_failures >= 0),
    is_enabled           BOOLEAN      NOT NULL DEFAULT TRUE,
    last_latency_ms      INTEGER,
    last_checked_at      TIMESTAMPTZ,
    created_at           TIMESTAMPTZ  NOT NULL DEFAULT NOW()
);

CREATE TABLE IF NOT EXISTS check_records (
    id            BIGSERIAL PRIMARY KEY,
    endpoint_id   INTEGER     NOT NULL REFERENCES endpoints(id) ON DELETE CASCADE,
    checked_at    TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    is_success    BOOLEAN     NOT NULL,
    latency_ms    INTEGER     NOT NULL DEFAULT 0 CHECK (latency_ms >= 0),
    error_message TEXT        NOT NULL DEFAULT ''
);

CREATE TABLE IF NOT EXISTS incidents (
    id          BIGSERIAL PRIMARY KEY,
    endpoint_id INTEGER     NOT NULL REFERENCES endpoints(id) ON DELETE CASCADE,
    started_at  TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    resolved_at TIMESTAMPTZ,
    summary     TEXT        NOT NULL DEFAULT ''
);

CREATE INDEX IF NOT EXISTS idx_check_records_endpoint_time
    ON check_records (endpoint_id, checked_at DESC);

CREATE INDEX IF NOT EXISTS idx_incidents_endpoint_started
    ON incidents (endpoint_id, started_at DESC);

CREATE UNIQUE INDEX IF NOT EXISTS idx_incidents_one_open_per_endpoint
    ON incidents (endpoint_id)
    WHERE resolved_at IS NULL;
