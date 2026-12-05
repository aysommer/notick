#pragma once

#include <QString>

/**
 * Runs the local search worker's line-delimited JSON protocol over its pipes.
 */
int runSearchWorker(const QString &assets, const QString &projectRoot, const QString &dataDirectory);
